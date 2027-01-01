#include "Comandos.hpp"

#include "retroforge/biblioteca/VarredorDeBiblioteca.hpp"
#include "retroforge/identification/FolhaDeFaixas.hpp"
#include "retroforge/scraping/BatchHashScanner.hpp"
#include "retroforge/scraping/MetadataScraperClient.hpp"
#include "retroforge/scraping/Sha1Calculator.hpp"
#include "retroforge/scraping/XxHashCalculator.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <system_error>
#include <thread>

namespace retroforge::cli {

namespace fs = std::filesystem;

namespace {

biblioteca::ResultadoVarredura varrer(const Opcoes &opcoes) {
    auto varredura =
        biblioteca::VarredorDeBiblioteca{}.varrer(opcoes.entradas, !opcoes.sem_subpastas);
    for (const auto &aviso : varredura.avisos) {
        std::cerr << "warning: " << aviso << "\n";
    }
    return varredura;
}

// Folhas .cue/.gdi sao representadas pela primeira faixa, como nos catalogos.
fs::path arquivo_de_dados(const fs::path &jogo) {
    auto faixas = identification::faixas_referenciadas(jogo);
    return faixas.empty() ? jogo : faixas.front();
}

fs::path nome_seguro(const std::string &oficial, const fs::path &original) {
    std::string nome = fs::path(oficial).stem().string();
    std::replace_if(
        nome.begin(), nome.end(), [](unsigned char c) { return c == '/' || c == '\\' || c < 32; },
        '_');
    if (nome.empty() || nome.front() == '.') {
        return original;
    }
    return original.parent_path() / (nome + original.extension().string());
}

void renomear(const fs::path &jogo, const std::string &oficial) {
    if (!identification::faixas_referenciadas(jogo).empty()) {
        std::cout << "    not renamed: the game has tracks referenced by "
                  << jogo.filename().string() << "\n";
        return;
    }
    auto destino = nome_seguro(oficial, jogo);
    std::error_code erro;
    if (destino == jogo) {
        return;
    }
    if (fs::exists(destino, erro)) {
        std::cout << "    not renamed: already exists " << destino.filename().string() << "\n";
        return;
    }
    fs::rename(jogo, destino, erro);
    std::cout << (erro ? "    rename failed: " + erro.message()
                       : "    renamed to " + destino.filename().string())
              << "\n";
}

} // namespace

int calcular_hashes(const Opcoes &opcoes) {
    auto varredura = varrer(opcoes);
    std::vector<fs::path> arquivos;
    for (const auto &jogo : varredura.arquivos) {
        arquivos.push_back(arquivo_de_dados(jogo));
    }

    scraping::BatchHashScanner leitor(std::make_unique<scraping::XxHashCalculator>(),
                                      std::max(1u, std::thread::hardware_concurrency() / 2));
    const auto hashes = leitor.hashear_lote(arquivos);

    bool completo = varredura.avisos.empty();
    for (const auto &arquivo : arquivos) {
        auto encontrado = hashes.find(arquivo.string());
        if (encontrado == hashes.end()) {
            std::cerr << "error: could not read " << arquivo.string() << "\n";
            completo = false;
            continue;
        }
        std::cout << encontrado->second << "  " << arquivo.string() << "\n";
    }
    return completo ? SUCESSO : FALHA;
}

int buscar_metadados(const Opcoes &opcoes) {
    auto varredura = varrer(opcoes);
    const char *url = std::getenv("RETROFORGE_API");
    scraping::MetadataScraperClient cliente(std::make_unique<scraping::Sha1Calculator>(),
                                            url ? url
                                                : scraping::MetadataScraperClient::URL_PADRAO);

    bool completo = varredura.avisos.empty();
    for (const auto &jogo : varredura.arquivos) {
        std::cout << jogo.string() << std::endl;
        if (opcoes.detalhamento == Detalhamento::Detalhado) {
            std::cout << "    hashing " << arquivo_de_dados(jogo).filename().string() << std::endl;
        }
        auto resultado = cliente.buscar_metadados(arquivo_de_dados(jogo));
        if (!resultado) {
            std::cout << "    lookup failed (network, server or read error)\n";
            completo = false;
        } else if (!resultado->hash_reconhecida) {
            std::cout << "    unknown (hack, translation or different dump)\n";
        } else {
            std::cout << "    " << *resultado->nome_oficial;
            if (resultado->plataforma) {
                std::cout << "  [" << *resultado->plataforma << "]";
            }
            std::cout << "\n";
            if (opcoes.renomear) {
                renomear(jogo, *resultado->nome_oficial);
            }
        }
    }
    return completo ? SUCESSO : FALHA;
}

} // namespace retroforge::cli
