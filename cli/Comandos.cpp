#include "Comandos.hpp"

#include "Formatacao.hpp"

#include "retroforge/batch/BatchConversionManager.hpp"
#include "retroforge/biblioteca/PlanejadorDeLote.hpp"
#include "retroforge/biblioteca/VarredorDeBiblioteca.hpp"
#include "retroforge/bootstrap/CompressionEngineFactory.hpp"
#include "retroforge/bootstrap/IdentificationEngineFactory.hpp"
#include "retroforge/concurrency/monitors/LinuxProcStatCpuMonitor.hpp"
#include "retroforge/identification/FolhaDeFaixas.hpp"
#include "retroforge/log/Registrador.hpp"
#include "retroforge/models/NomeDoConsole.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <csignal>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <poll.h>
#include <system_error>
#include <thread>
#include <unistd.h>

namespace retroforge::cli {

namespace fs = std::filesystem;
using biblioteca::ItemDoPlano;
using biblioteca::Situacao;
using compression::ResultadoRoteamento;

namespace {

volatile std::sig_atomic_t interrompido = 0;

void ao_interromper(int) { interrompido = 1; }

const char *descrever(Situacao situacao) {
    switch (situacao) {
    case Situacao::Pronto:
        return "ready";
    case Situacao::Bloqueado:
        return "blocked: converting could corrupt this format, keep it as it is";
    case Situacao::NaoReconhecido:
        return "not recognized";
    case Situacao::FaltaFolhaDeFaixas:
        return "missing the .cue file for this image";
    case Situacao::FaixaAusente:
        return "the sheet references tracks that do not exist";
    case Situacao::DestinoExistente:
        return "already converted (use --overwrite to redo)";
    case Situacao::DestinoRepetido:
        return "another file in this batch produces the same output";
    }
    return "";
}

struct Contexto {
    identification::ConsoleIdentifier identificador =
        bootstrap::IdentificationEngineFactory::criar();
    compression::CompressionRouter roteador = bootstrap::CompressionEngineFactory::criar();
};

// Devolve falso quando alguma entrada nao pode ser lida.
bool planejar(const Contexto &contexto, const Opcoes &opcoes, std::vector<ItemDoPlano> &plano) {
    auto varredura =
        biblioteca::VarredorDeBiblioteca{}.varrer(opcoes.entradas, !opcoes.sem_subpastas);
    for (const auto &aviso : varredura.avisos) {
        std::cerr << "warning: " << aviso << "\n";
    }

    biblioteca::PlanejadorDeLote planejador(contexto.identificador, contexto.roteador);
    plano = planejador.planejar(varredura.arquivos, {opcoes.pasta_de_saida, opcoes.sobrescrever});
    if (plano.empty() && opcoes.detalhamento != Detalhamento::Silencioso) {
        std::cout << "No games found.\n";
    }
    return varredura.avisos.empty();
}

void mostrar_totais(const std::vector<ItemDoPlano> &plano) {
    std::uintmax_t original = 0, estimado = 0;
    std::size_t prontos = 0;
    for (const auto &item : plano) {
        if (item.situacao == Situacao::Pronto) {
            ++prontos;
            original += item.tamanho_original;
            estimado += item.tamanho_estimado;
        }
    }
    std::cout << "\n" << prontos << " of " << plano.size() << " file(s) to convert";
    if (prontos > 0) {
        std::cout << ": " << formatar_tamanho(original) << " -> ~" << formatar_tamanho(estimado)
                  << " (estimated savings: " << formatar_tamanho(original - estimado) << ")";
    }
    std::cout << "\n";
}

void mostrar_plano(const std::vector<ItemDoPlano> &plano) {
    for (const auto &item : plano) {
        std::cout << std::left << std::setw(16) << models::nome_do_console(item.console) << " "
                  << item.origem.string() << "\n";
        if (item.situacao == Situacao::Pronto) {
            std::cout << "    " << formatar_tamanho(item.tamanho_original) << " -> ~"
                      << formatar_tamanho(item.tamanho_estimado) << "  "
                      << item.destino.filename().string() << "\n";
            if (!item.aviso.empty()) {
                std::cout << "    warning: " << item.aviso << "\n";
            }
        } else {
            std::cout << "    " << descrever(item.situacao) << "\n";
        }
    }
    mostrar_totais(plano);
}

// Acompanha o lote: uma linha por job encerrado e, no terminal, uma linha de progresso.
// Acompanha o lote: uma linha por job encerrado e, no terminal, uma linha de progresso.
class Painel {
  public:
    Painel(std::size_t total, Detalhamento detalhamento, log::Registrador *registro)
        : total_(total), detalhamento_(detalhamento), registro_(registro) {}

    void acompanhar(std::shared_ptr<models::ConversionJob> job) {
        if (detalhamento_ == Detalhamento::Detalhado) {
            const std::string nome = fs::path(job->caminho_origem()).filename().string();
            job->set_observador([this, nome](const std::string &linha) {
                std::lock_guard<std::mutex> trava(mutex_);
                limpar_linha();
                std::cout << "  [" << nome << "] " << linha << std::endl;
            });
        }
        jobs_.push_back(std::move(job));
    }

    void concluir(const std::shared_ptr<models::ConversionJob> &job,
                  ResultadoRoteamento resultado) {
        std::lock_guard<std::mutex> trava(mutex_);
        limpar_linha();
        const fs::path origem(job->caminho_origem());
        const bool silencioso = detalhamento_ == Detalhamento::Silencioso;

        if (registro_) {
            const char *estado = resultado == ResultadoRoteamento::Convertido  ? "ok"
                                 : resultado == ResultadoRoteamento::Cancelado ? "cancelled"
                                                                               : "failed";
            registro_->registrar(std::string(estado) + "  " + origem.string() +
                                 (job->mensagem_erro().empty() ? "" : "  " + job->mensagem_erro()));
        }

        switch (resultado) {
        case ResultadoRoteamento::Convertido: {
            ++convertidos_;
            if (silencioso) {
                break;
            }
            std::error_code erro;
            auto tamanho = fs::file_size(job->caminho_destino(), erro);
            std::cout << "[ok]        " << origem.string() << " -> "
                      << fs::path(job->caminho_destino()).filename().string();
            if (!erro) {
                std::cout << " (" << formatar_tamanho(tamanho) << ")";
            }
            std::cout << std::endl;
            break;
        }
        case ResultadoRoteamento::Cancelado:
            if (!silencioso) {
                std::cout << "[cancelled] " << origem.string() << std::endl;
            }
            break;
        default:
            std::cerr << "[failed]    " << origem.string() << "\n    "
                      << (job->mensagem_erro().empty() ? "conversion refused"
                                                       : job->mensagem_erro())
                      << std::endl;
            ++falhas_;
            break;
        }
        ++encerrados_;
    }

    void atualizar() {
        if (!terminal_) {
            return;
        }
        std::lock_guard<std::mutex> trava(mutex_);
        std::string linha =
            "[" + std::to_string(encerrados_.load()) + "/" + std::to_string(total_) + "]";
        for (std::size_t i = 0; i < jobs_.size(); ++i) {
            const auto &job = jobs_[i];
            int progresso = job->progresso();
            if (progresso > 0 && progresso < 100) {
                linha += " #" + std::to_string(i + 1) + " " +
                         fs::path(job->caminho_origem()).stem().string().substr(0, 20) + " " +
                         std::to_string(progresso) + "%";
            }
        }
        std::cerr << "\r\033[K" << linha.substr(0, 78) << std::flush;
    }

    void limpar_linha() {
        if (terminal_) {
            std::cerr << "\r\033[K" << std::flush;
        }
    }

    std::size_t encerrados() const { return encerrados_.load(); }
    std::size_t convertidos() const { return convertidos_; }
    std::size_t falhas() const { return falhas_; }

  private:
    const std::size_t total_;
    const Detalhamento detalhamento_;
    log::Registrador *registro_;
    const bool terminal_ = detalhamento_ != Detalhamento::Silencioso && isatty(STDERR_FILENO) != 0;
    std::mutex mutex_;
    std::vector<std::shared_ptr<models::ConversionJob>> jobs_;
    std::atomic<std::size_t> encerrados_{0};
    std::size_t convertidos_ = 0;
    std::size_t falhas_ = 0;
};

// So' um "y" ou "yes" explicito autoriza a conversao.
bool perguntar(std::size_t quantidade) {
    std::cerr << "Convert " << quantidade << " file(s)? [y/N] " << std::flush;
    std::string resposta;
    std::getline(std::cin, resposta);
    std::transform(resposta.begin(), resposta.end(), resposta.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return resposta == "y" || resposta == "yes";
}

// Sem bloquear: um numero digitado seguido de Enter cancela aquela conversao.
void atender_teclado(batch::BatchConversionManager &gerenciador,
                     const std::vector<ItemDoPlano> &itens, bool &teclado_aberto) {
    pollfd entrada{STDIN_FILENO, POLLIN, 0};
    if (!teclado_aberto || poll(&entrada, 1, 0) <= 0) {
        return;
    }
    std::string linha;
    if (!std::getline(std::cin, linha)) {
        teclado_aberto = false;
        return;
    }
    std::size_t numero = 0;
    for (char c : linha) {
        numero = c >= '0' && c <= '9' && numero <= itens.size()
                     ? numero * 10 + static_cast<std::size_t>(c - '0')
                     : itens.size() + 1;
    }
    if (numero >= 1 && numero <= itens.size()) {
        gerenciador.cancelar_job(itens[numero - 1].origem.string());
    }
}

} // namespace

int identificar(const Opcoes &opcoes) {
    Contexto contexto;
    std::vector<ItemDoPlano> plano;
    bool leitura_completa = planejar(contexto, opcoes, plano);

    for (const auto &item : plano) {
        std::cout << std::left << std::setw(16) << models::nome_do_console(item.console) << " "
                  << item.origem.string() << "\n";
        if (opcoes.detalhamento == Detalhamento::Detalhado) {
            std::cout << "    " << formatar_tamanho(item.tamanho_original) << "\n";
            for (const auto &faixa : identification::faixas_referenciadas(item.origem)) {
                std::cout << "    track: " << faixa.filename().string() << "\n";
            }
        }
    }
    return leitura_completa ? SUCESSO : FALHA;
}

int estimar(const Opcoes &opcoes) {
    Contexto contexto;
    std::vector<ItemDoPlano> plano;
    bool leitura_completa = planejar(contexto, opcoes, plano);
    if (!plano.empty()) {
        if (opcoes.detalhamento == Detalhamento::Silencioso) {
            mostrar_totais(plano);
        } else {
            mostrar_plano(plano);
        }
    }
    return leitura_completa ? SUCESSO : FALHA;
}

int comprimir(const Opcoes &opcoes) {
    const bool silencioso = opcoes.detalhamento == Detalhamento::Silencioso;
    Contexto contexto;
    std::vector<ItemDoPlano> plano;
    bool leitura_completa = planejar(contexto, opcoes, plano);
    if (plano.empty()) {
        return leitura_completa ? SUCESSO : FALHA;
    }

    if (!silencioso) {
        mostrar_plano(plano);
    }
    if (opcoes.simular) {
        if (!silencioso) {
            std::cout << "Dry run: nothing was changed.\n";
        }
        return leitura_completa ? SUCESSO : FALHA;
    }

    std::vector<ItemDoPlano> prontos;
    std::size_t sem_ferramenta = 0;
    for (const auto &item : plano) {
        if (item.situacao != Situacao::Pronto) {
            continue;
        }
        const auto *estrategia = contexto.roteador.estrategia_para(item.console);
        if (!estrategia->disponivel()) {
            std::cerr << "[failed]    " << item.origem.string() << ": install "
                      << estrategia->nome_ferramenta() << " (see 'retroforge check')\n";
            ++sem_ferramenta;
            continue;
        }
        prontos.push_back(item);
    }

    if (!prontos.empty() && !opcoes.confirmado) {
        if (isatty(STDIN_FILENO) == 0) {
            std::cerr << "error: confirmation required; use --yes to convert without asking\n";
            return USO_INCORRETO;
        }
        if (!perguntar(prontos.size())) {
            std::cerr << "Aborted: nothing was changed.\n";
            return SUCESSO;
        }
    }

    if (!opcoes.pasta_de_saida.empty()) {
        std::error_code erro;
        fs::create_directories(opcoes.pasta_de_saida, erro);
        if (erro) {
            std::cerr << "error: could not create " << opcoes.pasta_de_saida.string() << ": "
                      << erro.message() << "\n";
            return FALHA;
        }
    }

    std::unique_ptr<log::Registrador> registro;
    if (!opcoes.arquivo_de_log.empty()) {
        registro = std::make_unique<log::Registrador>(opcoes.arquivo_de_log);
    }

    bool teclado_aberto = isatty(STDIN_FILENO) != 0;
    if (teclado_aberto && !silencioso && prontos.size() > 1) {
        for (std::size_t i = 0; i < prontos.size(); ++i) {
            std::cout << "  #" << i + 1 << " " << prontos[i].origem.string() << "\n";
        }
        std::cout << "Type a number and press Enter to cancel one conversion; "
                     "Ctrl+C cancels all."
                  << std::endl;
    }

    Painel painel(prontos.size(), opcoes.detalhamento, registro.get());
    std::signal(SIGINT, ao_interromper);
    std::signal(SIGTERM, ao_interromper);
    std::signal(SIGHUP, ao_interromper);
    const auto inicio = std::chrono::steady_clock::now();

    {
        std::shared_ptr<concurrency::ICpuMonitor> monitor;
        if (opcoes.limite_cpu > 0) {
            monitor = std::make_shared<concurrency::monitors::LinuxProcStatCpuMonitor>();
        }
        batch::BatchConversionManager gerenciador(
            contexto.roteador, opcoes.tarefas, monitor, opcoes.limite_cpu,
            [&painel](const auto &job, ResultadoRoteamento resultado) {
                painel.concluir(job, resultado);
            });

        for (const auto &item : prontos) {
            auto job = std::make_shared<models::ConversionJob>(item.origem.string(), item.console);
            job->set_caminho_destino(item.destino.string());
            job->set_sobrescrever(opcoes.sobrescrever);
            painel.acompanhar(job);
            gerenciador.adicionar_job(job);
        }

        bool cancelando = false;
        while (painel.encerrados() < prontos.size()) {
            if (interrompido && !cancelando) {
                cancelando = true;
                gerenciador.cancelar_todos();
            }
            atender_teclado(gerenciador, prontos, teclado_aberto);
            painel.atualizar();
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        gerenciador.aguardar_conclusao();
        painel.limpar_linha();
    }

    const auto falhas = painel.falhas() + sem_ferramenta;
    if (!silencioso) {
        std::cout << "\nConverted: " << painel.convertidos() << " | Failed: " << falhas
                  << " | Skipped: " << plano.size() - prontos.size() - sem_ferramenta << "\n";
        if (painel.convertidos() > 0) {
            std::cout << "The original files were kept.\n";
        }
    }
    if (opcoes.detalhamento == Detalhamento::Detalhado) {
        const std::chrono::duration<double> duracao = std::chrono::steady_clock::now() - inicio;
        std::cout << "Elapsed time: " << std::fixed << std::setprecision(1) << duracao.count()
                  << " s\n";
    }

    if (interrompido) {
        return INTERROMPIDO;
    }
    return falhas == 0 && leitura_completa ? SUCESSO : FALHA;
}

int verificar(const Opcoes &opcoes) {
    Contexto contexto;
    const std::pair<models::Console, const char *> rotas[] = {
        {models::Console::PS1, "PS1, PS2, Saturn, Sega CD, Dreamcast -> .chd"},
        {models::Console::GameCube, "GameCube, Wii -> .rvz"},
        {models::Console::PSP, "PSP -> .cso"},
        {models::Console::SNES, "SNES, Mega Drive -> .zip"}};

    bool completo = true;
    for (const auto &[console, descricao] : rotas) {
        const auto *estrategia = contexto.roteador.estrategia_para(console);
        bool disponivel = estrategia->disponivel();
        completo &= disponivel;
        if (opcoes.detalhamento == Detalhamento::Silencioso && disponivel) {
            continue;
        }
        std::cout << (disponivel ? "[ok]      " : "[missing] ") << std::left << std::setw(14)
                  << estrategia->nome_ferramenta() << descricao << "\n";
    }
    return completo ? SUCESSO : FALHA;
}

} // namespace retroforge::cli
