#include "retroforge/compression/converters/ConversorExterno.hpp"

#include "retroforge/process/ExternalProcessHandle.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <deque>
#include <exception>

namespace retroforge::compression::converters {

std::optional<int> extrair_porcentagem(std::string_view linha) {
    auto sinal = linha.rfind('%');
    if (sinal == std::string_view::npos) {
        return std::nullopt;
    }

    auto inicio = sinal;
    while (inicio > 0 && (std::isdigit(static_cast<unsigned char>(linha[inicio - 1])) ||
                          linha[inicio - 1] == '.')) {
        --inicio;
    }

    int valor = 0;
    bool tem_digito = false;
    for (auto i = inicio; i < sinal && linha[i] != '.'; ++i) {
        valor = std::min(valor * 10 + (linha[i] - '0'), 1000);
        tem_digito = true;
    }

    if (!tem_digito || valor > 100) {
        return std::nullopt;
    }
    return valor;
}

bool ConversorExterno::comprimir(const std::shared_ptr<models::ConversionJob> &job,
                                 const std::filesystem::path &saida) {
    try {
        const auto comando = montar_comando(*job, saida);
        std::string texto_do_comando = "$";
        for (const auto &argumento : comando) {
            texto_do_comando += " " + argumento;
        }
        job->notificar(texto_do_comando);
        process::ExternalProcessHandle processo(comando);

        std::deque<std::string> ultimas_linhas;
        std::string linha;
        while (true) {
            if (job->is_cancelado()) {
                processo.encerrar();
                return false;
            }

            auto leitura = processo.ler_linha(linha, std::chrono::milliseconds(200));
            if (leitura == process::Leitura::Fim) {
                break;
            }
            if (leitura == process::Leitura::SemDados) {
                continue;
            }

            if (auto porcentagem = extrair_porcentagem(linha)) {
                job->set_progresso(*porcentagem);
            } else if (!linha.empty()) {
                job->notificar(linha);
                ultimas_linhas.push_back(linha);
                if (ultimas_linhas.size() > 3) {
                    ultimas_linhas.pop_front();
                }
            }
        }

        int codigo = processo.esperar();
        if (codigo != 0) {
            std::string mensagem =
                nome_ferramenta() + " exited with code " + std::to_string(codigo);
            for (const auto &detalhe : ultimas_linhas) {
                mensagem += "\n    " + detalhe;
            }
            job->set_mensagem_erro(std::move(mensagem));
            return false;
        }

        job->set_progresso(100);
        return true;

    } catch (const std::exception &erro) {
        job->set_mensagem_erro(erro.what());
        return false;
    }
}

} // namespace retroforge::compression::converters
