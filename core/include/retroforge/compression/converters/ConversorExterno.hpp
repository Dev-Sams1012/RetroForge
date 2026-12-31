#pragma once

#include "retroforge/compression/ICompressionStrategy.hpp"

#include <optional>
#include <string_view>
#include <vector>

namespace retroforge::compression::converters {

// Base das estrategias que delegam a um programa externo: executa, acompanha
// o progresso, atende cancelamento e confere o codigo de saida.
class ConversorExterno : public ICompressionStrategy {
  public:
    bool comprimir(const std::shared_ptr<models::ConversionJob> &job,
                   const std::filesystem::path &saida) override;

  protected:
    virtual std::vector<std::string> montar_comando(const models::ConversionJob &job,
                                                    const std::filesystem::path &saida) const = 0;
};

// Extrai a ultima porcentagem ("45.3%") de uma linha de saida.
std::optional<int> extrair_porcentagem(std::string_view linha);

} // namespace retroforge::compression::converters
