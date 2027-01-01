#include "retroforge/scraping/MetadataScraperClient.hpp"

#include <curl/curl.h>
#include <exception>
#include <nlohmann/json.hpp>

namespace retroforge::scraping {

using nlohmann::json;

namespace {

std::size_t acumular(char *dados, std::size_t tamanho, std::size_t quantidade, void *destino) {
    static_cast<std::string *>(destino)->append(dados, tamanho * quantidade);
    return tamanho * quantidade;
}

std::optional<std::string> texto_em(const json &documento, const char *ponteiro) {
    const json::json_pointer caminho(ponteiro);
    if (documento.contains(caminho) && documento[caminho].is_string()) {
        return documento[caminho].get<std::string>();
    }
    return std::nullopt;
}

} // namespace

std::optional<ResultadoScraping> interpretar_resposta(const std::string &corpo) {
    auto documento = json::parse(corpo, nullptr, false);
    if (documento.is_discarded() || !documento.is_object()) {
        return std::nullopt;
    }

    ResultadoScraping resultado;
    resultado.nome_oficial = texto_em(documento, "/signature/rom/name");
    if (!resultado.nome_oficial) {
        resultado.nome_oficial = texto_em(documento, "/name");
    }
    resultado.plataforma = texto_em(documento, "/platform/name");
    resultado.hash_reconhecida = resultado.nome_oficial.has_value();
    return resultado;
}

MetadataScraperClient::MetadataScraperClient(std::unique_ptr<IHashCalculator> calculadora_sha1,
                                             std::string url_base)
    : calculadora_(std::move(calculadora_sha1)), url_base_(std::move(url_base)) {}

std::optional<ResultadoScraping>
MetadataScraperClient::buscar_metadados(const std::filesystem::path &caminho) const {
    std::string pedido;
    try {
        pedido = json{{"sha1", calculadora_->calcular(caminho)}}.dump();
    } catch (const std::exception &) {
        return std::nullopt;
    }

    std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> conexao(curl_easy_init(),
                                                                &curl_easy_cleanup);
    if (!conexao) {
        return std::nullopt;
    }
    std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> cabecalhos(
        curl_slist_append(nullptr, "Content-Type: application/json"), &curl_slist_free_all);

    const std::string url = url_base_ + "/Lookup/ByHash";
    std::string corpo;
    curl_easy_setopt(conexao.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(conexao.get(), CURLOPT_HTTPHEADER, cabecalhos.get());
    curl_easy_setopt(conexao.get(), CURLOPT_POSTFIELDS, pedido.c_str());
    curl_easy_setopt(conexao.get(), CURLOPT_WRITEFUNCTION, acumular);
    curl_easy_setopt(conexao.get(), CURLOPT_WRITEDATA, &corpo);
    curl_easy_setopt(conexao.get(), CURLOPT_TIMEOUT, 20L);
    curl_easy_setopt(conexao.get(), CURLOPT_USERAGENT, "RetroForge");

    if (curl_easy_perform(conexao.get()) != CURLE_OK) {
        return std::nullopt;
    }

    long status = 0;
    curl_easy_getinfo(conexao.get(), CURLINFO_RESPONSE_CODE, &status);
    if (status == 404) {
        return ResultadoScraping{};
    }
    if (status != 200) {
        return std::nullopt;
    }
    return interpretar_resposta(corpo);
}

} // namespace retroforge::scraping
