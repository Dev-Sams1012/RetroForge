#include "retroforge/compression/converters/ChdmanConverter.hpp"

#include "retroforge/process/LocalizadorDeExecutavel.hpp"

#include <algorithm>
#include <cctype>

namespace retroforge::compression::converters {

bool ChdmanConverter::disponivel() const {
    return process::localizar_executavel("chdman").has_value();
}

std::vector<std::string> ChdmanConverter::montar_comando(const models::ConversionJob &job,
                                                         const std::filesystem::path &saida) const {
    const std::filesystem::path origem(job.caminho_origem());
    std::string extensao = origem.extension().string();
    std::transform(extensao.begin(), extensao.end(), extensao.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    // Imagem .iso de PS2 e' um DVD; o restante e' CD.
    const char *modo =
        extensao == ".iso" && job.console_alvo() == models::Console::PS2 ? "createdvd" : "createcd";

    return {"chdman", modo, "-i", origem.string(), "-o", saida.string()};
}

} // namespace retroforge::compression::converters
