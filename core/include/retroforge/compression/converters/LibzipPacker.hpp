#pragma once

#include "retroforge/compression/ICompressionStrategy.hpp"

namespace retroforge::compression::converters {

class LibzipPacker : public ICompressionStrategy {
  public:
    bool comprimir(const std::shared_ptr<models::ConversionJob> &job,
                   const std::filesystem::path &saida) override;
    std::string extensao_saida() const override { return ".zip"; }
    std::string nome_ferramenta() const override { return "libzip"; }
    bool disponivel() const override { return true; }
};

} // namespace retroforge::compression::converters
