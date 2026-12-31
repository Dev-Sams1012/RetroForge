#include "retroforge/process/LocalizadorDeExecutavel.hpp"

#include <cstdlib>
#include <sstream>
#include <unistd.h>

namespace retroforge::process {

std::optional<std::filesystem::path> localizar_executavel(const std::string &nome) {
    const char *variavel = std::getenv("PATH");
    if (!variavel) {
        return std::nullopt;
    }

    std::istringstream diretorios(variavel);
    std::string diretorio;
    while (std::getline(diretorios, diretorio, ':')) {
        if (diretorio.empty()) {
            continue;
        }
        auto candidato = std::filesystem::path(diretorio) / nome;
        std::error_code erro;
        if (std::filesystem::is_regular_file(candidato, erro) &&
            access(candidato.c_str(), X_OK) == 0) {
            return candidato;
        }
    }
    return std::nullopt;
}

} // namespace retroforge::process
