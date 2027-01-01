#pragma once

#include <cstddef>
#include <filesystem>
#include <vector>

namespace retroforge::cli {

enum CodigoDeSaida { SUCESSO = 0, FALHA = 1, USO_INCORRETO = 2, INTERROMPIDO = 130 };

enum class Detalhamento { Silencioso, Normal, Detalhado };

struct Opcoes {
    std::vector<std::filesystem::path> entradas;
    std::filesystem::path pasta_de_saida;
    std::filesystem::path arquivo_de_log;
    Detalhamento detalhamento = Detalhamento::Normal;
    bool sem_subpastas = false;
    bool sobrescrever = false;
    bool simular = false;
    bool confirmado = false; // --yes: nao perguntar antes de converter
    bool renomear = false;
    std::size_t tarefas = 1;
    double limite_cpu = 95.0; // 0 desativa a pausa automatica
};

int identificar(const Opcoes &opcoes);
int estimar(const Opcoes &opcoes);
int comprimir(const Opcoes &opcoes);
int verificar(const Opcoes &opcoes);
int calcular_hashes(const Opcoes &opcoes);
int buscar_metadados(const Opcoes &opcoes);

} // namespace retroforge::cli
