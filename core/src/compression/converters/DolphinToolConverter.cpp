#include "retroforge/compression/converters/DolphinToolConverter.hpp"

#include "retroforge/process/ExternalProcessHandle.hpp"
#include "retroforge/process/LocalizadorDeExecutavel.hpp"

#include <chrono>
#include <exception>

namespace retroforge::compression::converters {

namespace {

constexpr const char *APLICATIVO_FLATPAK = "org.DolphinEmu.dolphin-emu";

bool flatpak_tem_dolphin() {
    if (!process::localizar_executavel("flatpak")) {
        return false;
    }
    try {
        process::ExternalProcessHandle consulta({"flatpak", "info", APLICATIVO_FLATPAK});
        std::string linha;
        while (consulta.ler_linha(linha, std::chrono::milliseconds(200)) != process::Leitura::Fim) {
        }
        return consulta.esperar() == 0;
    } catch (const std::exception &) {
        return false;
    }
}

} // namespace

bool DolphinToolConverter::disponivel() const {
    return process::localizar_executavel("dolphin-tool").has_value() || flatpak_tem_dolphin();
}

std::vector<std::string>
DolphinToolConverter::montar_comando(const models::ConversionJob &job,
                                     const std::filesystem::path &saida) const {
    const std::filesystem::path origem(job.caminho_origem());
    std::vector<std::string> comando;
    if (process::localizar_executavel("dolphin-tool")) {
        comando = {"dolphin-tool"};
    } else {
        comando = {"flatpak", "run", "--command=dolphin-tool", APLICATIVO_FLATPAK};
    }

    for (const std::string &argumento :
         {std::string("convert"), std::string("-i"), origem.string(), std::string("-o"),
          saida.string(), std::string("-f"), std::string("rvz"), std::string("-b"),
          std::string("131072"), std::string("-c"), std::string("zstd"), std::string("-l"),
          std::string("5")}) {
        comando.push_back(argumento);
    }
    return comando;
}

} // namespace retroforge::compression::converters
