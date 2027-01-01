#pragma once

#include "retroforge/models/Console.hpp"

#include <atomic>
#include <functional>
#include <string>

namespace retroforge::models {

class ConversionJob {
  public:
    ConversionJob(std::string caminho_origem, Console console_alvo);

    const std::string &caminho_origem() const { return caminho_origem_; }
    Console console_alvo() const { return console_alvo_; }

    // Vazio = mesmo diretorio e nome da origem, com a extensao do conversor.
    const std::string &caminho_destino() const { return caminho_destino_; }
    void set_caminho_destino(std::string destino) { caminho_destino_ = std::move(destino); }

    bool sobrescrever() const { return sobrescrever_; }
    void set_sobrescrever(bool valor) { sobrescrever_ = valor; }

    // Preenchido pela thread que converte; ler somente apos o termino do job.
    const std::string &mensagem_erro() const { return mensagem_erro_; }
    void set_mensagem_erro(std::string mensagem) { mensagem_erro_ = std::move(mensagem); }

    // Recebe o comando executado e as linhas do conversor (pela thread do job).
    void set_observador(std::function<void(const std::string &)> observador) {
        observador_ = std::move(observador);
    }
    void notificar(const std::string &linha) const {
        if (observador_) {
            observador_(linha);
        }
    }

    void set_progresso(int progresso) { progresso_.store(progresso); }
    int progresso() const { return progresso_.load(); }

    void cancelar() { cancelado_.store(true); }
    bool is_cancelado() const { return cancelado_.load(); }

  private:
    std::string caminho_origem_;
    Console console_alvo_;
    std::string caminho_destino_;
    bool sobrescrever_{false};
    std::string mensagem_erro_;
    std::function<void(const std::string &)> observador_;
    std::atomic<int> progresso_{0};
    std::atomic<bool> cancelado_{false};
};

} // namespace retroforge::models
