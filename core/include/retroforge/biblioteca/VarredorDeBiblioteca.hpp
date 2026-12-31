#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace retroforge::biblioteca {

struct ResultadoVarredura {
    std::vector<std::filesystem::path> arquivos;
    std::vector<std::string> avisos;
};

// Transforma arquivos e pastas em uma lista ordenada de jogos candidatos.
// Faixas citadas por .cue/.gdi nao aparecem separadamente.
class VarredorDeBiblioteca {
  public:
    ResultadoVarredura varrer(const std::vector<std::filesystem::path> &entradas,
                              bool recursivo) const;
};

} // namespace retroforge::biblioteca
