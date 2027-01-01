#pragma once

#include "retroforge/models/Console.hpp"

#include <cstdint>

namespace retroforge::estimation {

struct EstimativaArmazenamento {
    std::uintmax_t tamanho_original = 0;
    std::uintmax_t tamanho_estimado = 0;
};

// Estimativa media por console; a taxa real depende do conteudo de cada jogo.
class StorageEstimator {
  public:
    EstimativaArmazenamento estimar(models::Console console, std::uintmax_t tamanho_original) const;
};

} // namespace retroforge::estimation
