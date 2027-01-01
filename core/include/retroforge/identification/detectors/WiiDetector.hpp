#pragma once

#include "retroforge/identification/IConsoleDetector.hpp"

namespace retroforge::identification::detectors {

class WiiDetector : public IConsoleDetector {
  public:
    bool matches(std::span<const uint8_t> cabecalho) const override;
    Console console() const override { return Console::Wii; }
};

} // namespace retroforge::identification::detectors
