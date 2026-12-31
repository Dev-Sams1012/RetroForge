#pragma once

#include <chrono>
#include <string>
#include <sys/types.h>
#include <vector>

namespace retroforge::process {

enum class Leitura { Linha, SemDados, Fim };

// Processo filho executado sem shell: os argumentos chegam intactos ao
// programa, entao nomes de arquivo nunca sao interpretados como comando.
class ExternalProcessHandle {
  public:
    explicit ExternalProcessHandle(const std::vector<std::string> &argumentos);
    ~ExternalProcessHandle();

    ExternalProcessHandle(const ExternalProcessHandle &) = delete;
    ExternalProcessHandle &operator=(const ExternalProcessHandle &) = delete;

    // Le stdout e stderr juntos; '\r' tambem encerra linha (barras de progresso).
    Leitura ler_linha(std::string &linha_destino, std::chrono::milliseconds espera);

    // Aguarda o fim e devolve o codigo de saida (128 + sinal se foi morto).
    int esperar();

    void encerrar();

  private:
    bool extrair_linha(std::string &linha_destino);

    pid_t pid_{-1};
    int descritor_{-1};
    int codigo_saida_{-1};
    std::string pendente_;
};

} // namespace retroforge::process
