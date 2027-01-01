#pragma once

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace retroforge::scraping {

// Entrega o arquivo em blocos de 4 MB, sem carrega-lo inteiro na memoria.
template <typename Consumidor>
void ler_em_blocos(const std::filesystem::path &caminho, Consumidor consumir) {
    std::ifstream arquivo(caminho, std::ios::binary);
    if (!arquivo) {
        throw std::runtime_error("nao foi possivel abrir " + caminho.string());
    }

    std::vector<char> bloco(4 * 1024 * 1024);
    while (arquivo) {
        arquivo.read(bloco.data(), static_cast<std::streamsize>(bloco.size()));
        if (arquivo.gcount() > 0) {
            consumir(bloco.data(), static_cast<std::size_t>(arquivo.gcount()));
        }
    }
    if (!arquivo.eof()) {
        throw std::runtime_error("erro de leitura em " + caminho.string());
    }
}

} // namespace retroforge::scraping
