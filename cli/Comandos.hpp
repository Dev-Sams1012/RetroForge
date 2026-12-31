#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace retroforge::cli {

enum CodigoDeSaida { SUCESSO = 0, FALHA = 1, USO_INCORRETO = 2, INTERROMPIDO = 130 };

struct Opcoes {
    std::vector<std::filesystem::path> entradas;
    std::filesystem::path pasta_de_saida;
    bool sem_subpastas = false;
    bool sobrescrever = false;
    bool simular = false;
    std::size_t tarefas = 1;
    double limite_cpu = 95.0; // 0 desativa a pausa automatica
};

int identificar(const Opcoes &opcoes);
int estimar(const Opcoes &opcoes);
int comprimir(const Opcoes &opcoes);
int verificar();

} // namespace retroforge::cli
