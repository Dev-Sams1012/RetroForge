#pragma once

#include "retroforge/models/ConversionJob.hpp"

#include <filesystem>
#include <memory>
#include <string>

namespace retroforge::compression {

class ICompressionStrategy {
  public:
    virtual ~ICompressionStrategy() = default;

    // Grava o resultado em "saida". Em caso de falha, descreve o motivo no job.
    virtual bool comprimir(const std::shared_ptr<models::ConversionJob> &job,
                           const std::filesystem::path &saida) = 0;

    virtual std::string extensao_saida() const = 0;
    virtual std::string nome_ferramenta() const = 0;
    virtual bool disponivel() const = 0;
};

} // namespace retroforge::compression
