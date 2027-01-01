#pragma once

#include "retroforge/identification/IConsoleDetector.hpp"

namespace retroforge::identification::detectors {

class PspDetector : public IConsoleDetector {
  public:
    bool matches(std::span<const uint8_t> cabecalho) const override;
    Console console() const override { return Console::PSP; }
};

} // namespace retroforge::identification::detectors
