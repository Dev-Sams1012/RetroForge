#pragma once

#include "retroforge/compression/converters/ConversorExterno.hpp"

namespace retroforge::compression::converters {

class DolphinToolConverter : public ConversorExterno {
  public:
    std::string extensao_saida() const override { return ".rvz"; }
    std::string nome_ferramenta() const override { return "dolphin-tool"; }
    bool disponivel() const override;

  protected:
    std::vector<std::string> montar_comando(const models::ConversionJob &job,
                                            const std::filesystem::path &saida) const override;
};

} // namespace retroforge::compression::converters
