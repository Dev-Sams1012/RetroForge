#pragma once

#include "retroforge/identification/IConsoleDetector.hpp"

namespace retroforge::identification::detectors {

class Ps2Detector : public IConsoleDetector {
  public:
    bool matches(std::span<const uint8_t> cabecalho) const override;
    Console console() const override { return Console::PS2; }
};

} // namespace retroforge::identification::detectors
