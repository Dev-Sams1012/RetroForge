#include "retroforge/identification/detectors/WiiDetector.hpp"

#include <algorithm>
#include <array>

namespace retroforge::identification::detectors {

bool WiiDetector::matches(std::span<const uint8_t> cabecalho) const {
    static constexpr std::array<uint8_t, 4> MAGICO = {0x5D, 0x1C, 0x9E, 0xA3};
    static constexpr size_t POSICAO = 0x18;

    return cabecalho.size() >= POSICAO + MAGICO.size() &&
           std::equal(MAGICO.begin(), MAGICO.end(), cabecalho.begin() + POSICAO);
}

} // namespace retroforge::identification::detectors
