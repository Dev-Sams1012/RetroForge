#include "retroforge/identification/detectors/SnesDetector.hpp"

#include "retroforge/identification/Extensao.hpp"

namespace retroforge::identification::detectors {

bool SnesDetector::matches(const std::filesystem::path &caminho) const {
    std::string ext = extensao_minuscula(caminho);
    return ext == ".smc" || ext == ".sfc";
}

} // namespace retroforge::identification::detectors