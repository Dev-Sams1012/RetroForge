#include "retroforge/identification/detectors/DreamcastCdiDetector.hpp"

#include "retroforge/identification/Extensao.hpp"

namespace retroforge::identification::detectors {

bool DreamcastCdiDetector::matches(const std::filesystem::path &caminho) const {
    return extensao_minuscula(caminho) == ".cdi";
}

} // namespace retroforge::identification::detectors