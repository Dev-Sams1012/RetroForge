#pragma once

#include "retroforge/compression/converters/ConversorExterno.hpp"

namespace retroforge::compression::converters {

class MaxcsoConverter : public ConversorExterno {
  public:
    std::string extensao_saida() const override { return ".cso"; }
    std::string nome_ferramenta() const override { return "maxcso"; }
    bool disponivel() const override;

  protected:
    std::vector<std::string> montar_comando(const models::ConversionJob &job,
                                            const std::filesystem::path &saida) const override;
};

} // namespace retroforge::compression::converters
