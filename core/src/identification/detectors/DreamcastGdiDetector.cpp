#include "retroforge/identification/detectors/DreamcastGdiDetector.hpp"

#include "retroforge/identification/Extensao.hpp"

namespace retroforge::identification::detectors {

bool DreamcastGdiDetector::matches(const std::filesystem::path &caminho) const {
    return extensao_minuscula(caminho) == ".gdi";
}

} // namespace retroforge::identification::detectors