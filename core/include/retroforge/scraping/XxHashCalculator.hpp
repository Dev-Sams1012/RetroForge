#pragma once

#include "retroforge/scraping/IHashCalculator.hpp"

namespace retroforge::scraping {

class XxHashCalculator : public IHashCalculator {
  public:
    std::string calcular(const std::filesystem::path &caminho) const override;
};

} // namespace retroforge::scraping
