#pragma once

#include "retroforge/scraping/IHashCalculator.hpp"

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace retroforge::scraping {

struct ResultadoScraping {
    bool hash_reconhecida = false;
    std::optional<std::string> nome_oficial;
    std::optional<std::string> plataforma;
};

// Consulta o Hasheous pelo SHA-1 do arquivo. So' e' usado a pedido do usuario.
class MetadataScraperClient {
  public:
    static constexpr const char *URL_PADRAO = "https://hasheous.org/api/v1";

    explicit MetadataScraperClient(std::unique_ptr<IHashCalculator> calculadora_sha1,
                                   std::string url_base = URL_PADRAO);

    // nullopt = falha de rede, do servidor ou de leitura do arquivo.
    std::optional<ResultadoScraping> buscar_metadados(const std::filesystem::path &caminho) const;

  private:
    std::unique_ptr<IHashCalculator> calculadora_;
    std::string url_base_;
};

// Traduz o corpo JSON de uma consulta bem-sucedida.
std::optional<ResultadoScraping> interpretar_resposta(const std::string &corpo);

} // namespace retroforge::scraping
