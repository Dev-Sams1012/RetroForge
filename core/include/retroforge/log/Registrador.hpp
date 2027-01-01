#pragma once

#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>

namespace retroforge::log {

// Acrescenta linhas com data e hora a um arquivo; seguro entre threads.
class Registrador {
  public:
    // Lanca std::runtime_error se o arquivo nao puder ser aberto.
    explicit Registrador(const std::filesystem::path &caminho);

    void registrar(const std::string &mensagem);

  private:
    std::mutex mutex_;
    std::ofstream arquivo_;
};

} // namespace retroforge::log
