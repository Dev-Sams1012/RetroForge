#pragma once

#include "retroforge/concurrency/ThreadPool.hpp"
#include "retroforge/scraping/IHashCalculator.hpp"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace retroforge::scraping {

class BatchHashScanner {
  public:
    BatchHashScanner(std::unique_ptr<IHashCalculator> calculadora, std::size_t numero_de_threads);

    // Arquivos que nao puderam ser lidos ficam fora do mapa.
    std::unordered_map<std::string, std::string>
    hashear_lote(const std::vector<std::filesystem::path> &caminhos);

  private:
    std::unique_ptr<IHashCalculator> calculadora_;
    concurrency::ThreadPool pool_;
};

} // namespace retroforge::scraping
