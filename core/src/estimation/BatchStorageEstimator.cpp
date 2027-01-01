#include "retroforge/estimation/BatchStorageEstimator.hpp"

#include "retroforge/identification/FolhaDeFaixas.hpp"

#include <system_error>

namespace retroforge::estimation {

namespace {

std::uintmax_t tamanho_de(const std::filesystem::path &arquivo) {
    std::error_code erro;
    auto tamanho = std::filesystem::file_size(arquivo, erro);
    return erro ? 0 : tamanho;
}

} // namespace

BatchStorageEstimator::BatchStorageEstimator(std::size_t numero_de_threads)
    : pool_(numero_de_threads) {}

std::vector<EstimativaArmazenamento>
BatchStorageEstimator::estimar_lote(const std::vector<ItemParaEstimativa> &itens) {
    std::vector<EstimativaArmazenamento> resultados(itens.size());

    // Cada tarefa grava em um indice proprio, entao nao ha disputa.
    for (std::size_t i = 0; i < itens.size(); ++i) {
        pool_.enfileirar([this, i, &itens, &resultados] {
            auto tamanho = tamanho_de(itens[i].caminho);
            for (const auto &faixa : identification::faixas_referenciadas(itens[i].caminho)) {
                tamanho += tamanho_de(faixa);
            }
            resultados[i] = estimador_.estimar(itens[i].console, tamanho);
        });
    }

    pool_.aguardar_ociosidade();
    return resultados;
}

} // namespace retroforge::estimation
