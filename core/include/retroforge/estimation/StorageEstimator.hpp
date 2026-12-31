#pragma once

#include "retroforge/models/Console.hpp"

#include <cstdint>

namespace retroforge::estimation {

// Estimativa media por console; a taxa real depende do conteudo de cada jogo.
class StorageEstimator {
  public:
    std::uintmax_t estimar(models::Console console, std::uintmax_t tamanho_original) const;
};

} // namespace retroforge::estimation
