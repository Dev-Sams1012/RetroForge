#pragma once

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

// Arnes minimo de testes: sem dependencias externas.
inline int falhas = 0;

#define VERIFICAR(condicao)                                                                        \
    do {                                                                                           \
        if (!(condicao)) {                                                                         \
            std::cerr << __FILE__ << ":" << __LINE__ << ": falhou: " << #condicao << "\n";         \
            ++falhas;                                                                              \
        }                                                                                          \
    } while (false)

struct DiretorioTemporario {
    std::filesystem::path caminho;

    DiretorioTemporario() {
        std::string modelo =
            (std::filesystem::temp_directory_path() / "retroforge-XXXXXX").string();
        if (!mkdtemp(modelo.data())) {
            std::abort();
        }
        caminho = modelo;
    }
    ~DiretorioTemporario() { std::filesystem::remove_all(caminho); }

    std::filesystem::path escrever(const std::string &nome, const std::string &conteudo) const {
        auto destino = caminho / nome;
        std::filesystem::create_directories(destino.parent_path());
        std::ofstream(destino, std::ios::binary) << conteudo;
        return destino;
    }
};
