#include "retroforge/identification/detectors/CueSheetResolver.hpp"

#include "retroforge/identification/Extensao.hpp"
#include "retroforge/identification/FolhaDeFaixas.hpp"

namespace retroforge::identification::detectors {

std::optional<std::filesystem::path>
CueSheetResolver::resolve(const std::filesystem::path &caminho) const {
    if (extensao_minuscula(caminho) != ".cue") {
        return std::nullopt;
    }

    auto faixas = faixas_referenciadas(caminho);
    if (faixas.empty()) {
        return std::nullopt;
    }
    return faixas.front();
}

} // namespace retroforge::identification::detectors
