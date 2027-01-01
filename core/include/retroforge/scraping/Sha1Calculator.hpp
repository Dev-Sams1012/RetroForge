#pragma once

#include "retroforge/scraping/IHashCalculator.hpp"

namespace retroforge::scraping {

class Sha1Calculator : public IHashCalculator {
  public:
    std::string calcular(const std::filesystem::path &caminho) const override;
};

} // namespace retroforge::scraping
