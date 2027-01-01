#pragma once

#include "retroforge/compression/CompressionRouter.hpp"
#include "retroforge/estimation/BatchStorageEstimator.hpp"
#include "retroforge/identification/ConsoleIdentifier.hpp"
#include "retroforge/models/Console.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace retroforge::biblioteca {

enum class Situacao {
    Pronto,
    Bloqueado,
    NaoReconhecido,
    FaltaFolhaDeFaixas,
    FaixaAusente,
    DestinoExistente,
    DestinoRepetido
};

struct ItemDoPlano {
    std::filesystem::path origem;
    std::filesystem::path destino; // vazio quando nao ha conversao possivel
    models::Console console = models::Console::Desconhecido;
    Situacao situacao = Situacao::NaoReconhecido;
    std::uintmax_t tamanho_original = 0;
    std::uintmax_t tamanho_estimado = 0;
    std::string aviso; // recomendacao para o usuario, se houver
};

struct OpcoesDoPlano {
    std::filesystem::path pasta_de_saida; // vazia = ao lado de cada origem
    bool sobrescrever = false;
};

// Decide, sem alterar nada no disco, o que sera feito com cada arquivo.
class PlanejadorDeLote {
  public:
    PlanejadorDeLote(const identification::ConsoleIdentifier &identificador,
                     const compression::CompressionRouter &roteador)
        : identificador_(identificador), roteador_(roteador) {}

    std::vector<ItemDoPlano> planejar(const std::vector<std::filesystem::path> &arquivos,
                                      const OpcoesDoPlano &opcoes) const;

  private:
    const identification::ConsoleIdentifier &identificador_;
    const compression::CompressionRouter &roteador_;
};

} // namespace retroforge::biblioteca
