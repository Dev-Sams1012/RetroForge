#include "retroforge/scraping/BatchHashScanner.hpp"

#include <exception>
#include <mutex>

namespace retroforge::scraping {

BatchHashScanner::BatchHashScanner(std::unique_ptr<IHashCalculator> calculadora,
                                   std::size_t numero_de_threads)
    : calculadora_(std::move(calculadora)), pool_(numero_de_threads) {}

std::unordered_map<std::string, std::string>
BatchHashScanner::hashear_lote(const std::vector<std::filesystem::path> &caminhos) {
    std::unordered_map<std::string, std::string> resultados;
    std::mutex mutex_resultados;

    for (const auto &caminho : caminhos) {
        pool_.enfileirar([this, &caminho, &resultados, &mutex_resultados] {
            try {
                auto hash = calculadora_->calcular(caminho);
                std::lock_guard<std::mutex> trava(mutex_resultados);
                resultados[caminho.string()] = std::move(hash);
            } catch (const std::exception &) {
                // A ausencia no mapa sinaliza a falha a quem chamou.
            }
        });
    }

    pool_.aguardar_ociosidade();
    return resultados;
}

} // namespace retroforge::scraping
