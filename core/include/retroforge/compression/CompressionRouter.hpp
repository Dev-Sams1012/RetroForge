#pragma once

#include "retroforge/compression/ICompressionStrategy.hpp"
#include "retroforge/models/Console.hpp"
#include "retroforge/models/ConversionJob.hpp"

#include <filesystem>
#include <memory>
#include <unordered_map>

namespace retroforge::compression {

enum class ResultadoRoteamento {
    Convertido,
    BloqueadoPorSeguranca,
    ConsoleNaoSuportado,
    DestinoExistente,
    FerramentaAusente,
    Falhou,
    Cancelado
};

class CompressionRouter {
  public:
    void register_strategy(models::Console console,
                           std::shared_ptr<ICompressionStrategy> estrategia);

    // Nulo para consoles bloqueados ou sem rota.
    const ICompressionStrategy *estrategia_para(models::Console console) const;

    // A saida so recebe o nome final quando a conversao termina com sucesso.
    ResultadoRoteamento rotear(const std::shared_ptr<models::ConversionJob> &job);

  private:
    std::unordered_map<models::Console, std::shared_ptr<ICompressionStrategy>> estrategias_;
};

bool bloqueado_por_seguranca(models::Console console);

} // namespace retroforge::compression
