#pragma once

#include <filesystem>
#include <string>

namespace retroforge::scraping {

// Hash hexadecimal de um arquivo inteiro, lido em blocos.
class IHashCalculator {
  public:
    virtual ~IHashCalculator() = default;

    // Lanca std::runtime_error se o arquivo nao puder ser lido.
    // Deve ser seguro chamar de varias threads ao mesmo tempo.
    virtual std::string calcular(const std::filesystem::path &caminho) const = 0;
};

} // namespace retroforge::scraping
