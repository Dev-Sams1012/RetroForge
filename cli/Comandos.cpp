#include "Comandos.hpp"

#include "Formatacao.hpp"

#include "retroforge/batch/BatchConversionManager.hpp"
#include "retroforge/biblioteca/PlanejadorDeLote.hpp"
#include "retroforge/biblioteca/VarredorDeBiblioteca.hpp"
#include "retroforge/bootstrap/CompressionEngineFactory.hpp"
#include "retroforge/bootstrap/IdentificationEngineFactory.hpp"
#include "retroforge/concurrency/monitors/LinuxProcStatCpuMonitor.hpp"
#include "retroforge/log/Registrador.hpp"
#include "retroforge/models/NomeDoConsole.hpp"

#include <algorithm>
#include <atomic>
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
        return "pronto";
    case Situacao::Bloqueado:
        return "bloqueado: converter pode corromper este formato, mantenha como esta";
    case Situacao::NaoReconhecido:
        return "nao reconhecido";
    case Situacao::FaltaFolhaDeFaixas:
        return "falta o arquivo .cue desta imagem";
    case Situacao::FaixaAusente:
        return "a folha cita faixas que nao existem";
    case Situacao::DestinoExistente:
        return "ja convertido (use --sobrescrever para refazer)";
    case Situacao::DestinoRepetido:
        return "outro arquivo deste lote gera o mesmo destino";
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
        std::cerr << "aviso: " << aviso << "\n";
    }

    biblioteca::PlanejadorDeLote planejador(contexto.identificador, contexto.roteador);
    plano = planejador.planejar(varredura.arquivos, {opcoes.pasta_de_saida, opcoes.sobrescrever});
    if (plano.empty()) {
        std::cout << "Nenhum jogo encontrado.\n";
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
    std::cout << "\n" << prontos << " de " << plano.size() << " arquivo(s) a converter";
    if (prontos > 0) {
        std::cout << ": " << formatar_tamanho(original) << " -> ~" << formatar_tamanho(estimado)
                  << " (economia estimada de " << formatar_tamanho(original - estimado) << ")";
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
                std::cout << "    aviso: " << item.aviso << "\n";
            }
        } else {
            std::cout << "    " << descrever(item.situacao) << "\n";
        }
    }
    mostrar_totais(plano);
}

// Acompanha o lote: uma linha por job encerrado e, no terminal, uma linha de progresso.
class Painel {
  public:
    Painel(std::size_t total, log::Registrador *registro) : total_(total), registro_(registro) {}

    void acompanhar(std::shared_ptr<models::ConversionJob> job) { jobs_.push_back(std::move(job)); }

    void concluir(const std::shared_ptr<models::ConversionJob> &job,
                  ResultadoRoteamento resultado) {
        std::lock_guard<std::mutex> trava(mutex_);
        limpar_linha();
        const fs::path origem(job->caminho_origem());

        if (registro_) {
            const char *estado = resultado == ResultadoRoteamento::Convertido  ? "ok"
                                 : resultado == ResultadoRoteamento::Cancelado ? "cancelado"
                                                                               : "falhou";
            registro_->registrar(std::string(estado) + "  " + origem.string() +
                                 (job->mensagem_erro().empty() ? "" : "  " + job->mensagem_erro()));
        }

        switch (resultado) {
        case ResultadoRoteamento::Convertido: {
            std::error_code erro;
            auto tamanho = fs::file_size(job->caminho_destino(), erro);
            std::cout << "[ok]        " << origem.string() << " -> "
                      << fs::path(job->caminho_destino()).filename().string();
            if (!erro) {
                std::cout << " (" << formatar_tamanho(tamanho) << ")";
            }
            std::cout << std::endl;
            ++convertidos_;
            break;
        }
        case ResultadoRoteamento::Cancelado:
            std::cout << "[cancelado] " << origem.string() << std::endl;
            break;
        default:
            std::cout << "[falhou]    " << origem.string() << "\n    "
                      << (job->mensagem_erro().empty() ? "conversao recusada"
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
    log::Registrador *registro_;
    const bool terminal_ = isatty(STDERR_FILENO) != 0;
    std::mutex mutex_;
    std::vector<std::shared_ptr<models::ConversionJob>> jobs_;
    std::atomic<std::size_t> encerrados_{0};
    std::size_t convertidos_ = 0;
    std::size_t falhas_ = 0;
};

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
        numero = c >= '0' && c <= '9' && numero <= itens.size() ? numero * 10 + (c - '0')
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
    }
    return leitura_completa ? SUCESSO : FALHA;
}

int estimar(const Opcoes &opcoes) {
    Contexto contexto;
    std::vector<ItemDoPlano> plano;
    bool leitura_completa = planejar(contexto, opcoes, plano);
    if (!plano.empty()) {
        mostrar_plano(plano);
    }
    return leitura_completa ? SUCESSO : FALHA;
}

int comprimir(const Opcoes &opcoes) {
    Contexto contexto;
    std::vector<ItemDoPlano> plano;
    bool leitura_completa = planejar(contexto, opcoes, plano);
    if (plano.empty()) {
        return leitura_completa ? SUCESSO : FALHA;
    }

    if (opcoes.simular) {
        mostrar_plano(plano);
        std::cout << "Simulacao: nada foi alterado.\n";
        return leitura_completa ? SUCESSO : FALHA;
    }

    if (!opcoes.pasta_de_saida.empty()) {
        std::error_code erro;
        fs::create_directories(opcoes.pasta_de_saida, erro);
        if (erro) {
            std::cerr << "erro: nao foi possivel criar " << opcoes.pasta_de_saida.string() << ": "
                      << erro.message() << "\n";
            return FALHA;
        }
    }

    std::vector<ItemDoPlano> prontos;
    std::size_t sem_ferramenta = 0;
    for (const auto &item : plano) {
        if (item.situacao != Situacao::Pronto) {
            std::cout << "[ignorado]  " << item.origem.string() << ": " << descrever(item.situacao)
                      << "\n";
            continue;
        }
        const auto *estrategia = contexto.roteador.estrategia_para(item.console);
        if (!estrategia->disponivel()) {
            std::cout << "[falhou]    " << item.origem.string() << ": instale "
                      << estrategia->nome_ferramenta() << " (veja 'retroforge verificar')\n";
            ++sem_ferramenta;
            continue;
        }
        prontos.push_back(item);
    }

    std::unique_ptr<log::Registrador> registro;
    if (!opcoes.arquivo_de_log.empty()) {
        registro = std::make_unique<log::Registrador>(opcoes.arquivo_de_log);
    }

    bool teclado_aberto = isatty(STDIN_FILENO) != 0;
    if (teclado_aberto && prontos.size() > 1) {
        for (std::size_t i = 0; i < prontos.size(); ++i) {
            std::cout << "  #" << i + 1 << " " << prontos[i].origem.string() << "\n";
        }
        std::cout << "Digite o numero e Enter para cancelar uma conversao; Ctrl+C cancela tudo."
                  << std::endl;
    }

    Painel painel(prontos.size(), registro.get());
    std::signal(SIGINT, ao_interromper);
    std::signal(SIGTERM, ao_interromper);
    std::signal(SIGHUP, ao_interromper);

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
    std::cout << "\nConvertidos: " << painel.convertidos() << " | Falhas: " << falhas
              << " | Ignorados: " << plano.size() - prontos.size() - sem_ferramenta << "\n";
    if (painel.convertidos() > 0) {
        std::cout << "Os originais foram mantidos.\n";
    }

    if (interrompido) {
        return INTERROMPIDO;
    }
    return falhas == 0 && leitura_completa ? SUCESSO : FALHA;
}

int verificar() {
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
        std::cout << (disponivel ? "[ok]      " : "[ausente] ") << std::left << std::setw(14)
                  << estrategia->nome_ferramenta() << descricao << "\n";
    }
    return completo ? SUCESSO : FALHA;
}

} // namespace retroforge::cli
