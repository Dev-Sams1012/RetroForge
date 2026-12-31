#include "retroforge/identification/FolhaDeFaixas.hpp"

#include "retroforge/identification/Extensao.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

namespace retroforge::identification {

std::vector<std::filesystem::path> faixas_referenciadas(const std::filesystem::path &folha) {
    std::vector<std::filesystem::path> faixas;
    const bool eh_cue = extensao_minuscula(folha) == ".cue";
    if (!eh_cue && extensao_minuscula(folha) != ".gdi") {
        return faixas;
    }

    std::ifstream arquivo(folha);
    std::string linha;
    while (std::getline(arquivo, linha)) {
        std::istringstream campos(linha);
        std::string nome;

        if (eh_cue) {
            std::string comando;
            if (!(campos >> comando) || comando != "FILE") {
                continue;
            }
        } else {
            std::string numero, posicao, tipo, setor;
            if (!(campos >> numero >> posicao >> tipo >> setor)) {
                continue;
            }
        }

        // std::quoted aceita nomes com e sem aspas; '\0' como escape preserva '\'.
        if (campos >> std::quoted(nome, '"', '\0')) {
            faixas.push_back(folha.parent_path() / nome);
        }
    }
    return faixas;
}

} // namespace retroforge::identification
