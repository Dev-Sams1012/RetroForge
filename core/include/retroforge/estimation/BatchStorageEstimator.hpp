#pragma once

#include "retroforge/concurrency/ThreadPool.hpp"
#include "retroforge/estimation/StorageEstimator.hpp"
#include "retroforge/models/Console.hpp"

#include <cstddef>
#include <filesystem>
#include <vector>

namespace retroforge::estimation {

struct ItemParaEstimativa {
    std::filesystem::path caminho;
    models::Console console;
};

// Mede e estima varios jogos em paralelo, somando as faixas de .cue/.gdi.
class BatchStorageEstimator {
  public:
    explicit BatchStorageEstimator(std::size_t numero_de_threads);

    // Resultados na mesma ordem da entrada.
    std::vector<EstimativaArmazenamento> estimar_lote(const std::vector<ItemParaEstimativa> &itens);

  private:
    StorageEstimator estimador_;
    concurrency::ThreadPool pool_;
};

} // namespace retroforge::estimation
