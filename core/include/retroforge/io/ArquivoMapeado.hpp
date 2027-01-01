#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace retroforge::io {

// Mapeia em memoria o inicio de um arquivo, somente leitura e sem copia.
class ArquivoMapeado {
  public:
    // Lanca std::runtime_error se o arquivo nao puder ser mapeado.
    ArquivoMapeado(const std::string &caminho, std::size_t tamanho_maximo);
    ~ArquivoMapeado();

    ArquivoMapeado(const ArquivoMapeado &) = delete;
    ArquivoMapeado &operator=(const ArquivoMapeado &) = delete;

    std::span<const std::uint8_t> dados() const { return {inicio_, tamanho_}; }

  private:
    const std::uint8_t *inicio_ = nullptr;
    std::size_t tamanho_ = 0;
};

} // namespace retroforge::io
