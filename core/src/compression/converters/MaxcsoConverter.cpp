#include "retroforge/compression/converters/MaxcsoConverter.hpp"

#include "retroforge/process/LocalizadorDeExecutavel.hpp"

namespace retroforge::compression::converters {

bool MaxcsoConverter::disponivel() const {
    return process::localizar_executavel("maxcso").has_value();
}

std::vector<std::string> MaxcsoConverter::montar_comando(const models::ConversionJob &job,
                                                         const std::filesystem::path &saida) const {
    const std::filesystem::path origem(job.caminho_origem());
    return {"maxcso", origem.string(), "-o", saida.string()};
}

} // namespace retroforge::compression::converters
