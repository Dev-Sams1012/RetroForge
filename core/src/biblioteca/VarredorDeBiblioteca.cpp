#include "retroforge/biblioteca/VarredorDeBiblioteca.hpp"

#include "retroforge/identification/Extensao.hpp"
#include "retroforge/identification/FolhaDeFaixas.hpp"

#include <algorithm>
#include <array>
#include <set>
#include <string_view>
#include <system_error>

namespace retroforge::biblioteca {

namespace fs = std::filesystem;

namespace {

constexpr std::array<std::string_view, 12> EXTENSOES = {
    ".cue", ".gdi", ".cdi", ".iso", ".bin", ".img", ".pbp", ".smc", ".sfc", ".md", ".gen", ".32x"};

bool candidato(const fs::path &caminho) {
    auto extensao = identification::extensao_minuscula(caminho);
    bool conhecido = std::find(EXTENSOES.begin(), EXTENSOES.end(), extensao) != EXTENSOES.end();
    // Sobras de conversoes interrompidas a forca.
    return conhecido && caminho.stem().extension() != ".parcial";
}

bool oculto(const fs::path &caminho) { return caminho.filename().string().starts_with('.'); }

template <typename Iterador> void percorrer(const fs::path &pasta, ResultadoVarredura &resultado) {
    std::error_code erro;
    Iterador atual(pasta, fs::directory_options::skip_permission_denied, erro);
    for (const Iterador fim; !erro && atual != fim; atual.increment(erro)) {
        if (oculto(atual->path())) {
            if constexpr (requires { atual.disable_recursion_pending(); }) {
                atual.disable_recursion_pending();
            }
            continue;
        }
        std::error_code erro_tipo;
        if (atual->is_regular_file(erro_tipo) && candidato(atual->path())) {
            resultado.arquivos.push_back(atual->path());
        }
    }
    if (erro) {
        resultado.avisos.push_back("Erro ao ler " + pasta.string() + ": " + erro.message());
    }
}

} // namespace

ResultadoVarredura VarredorDeBiblioteca::varrer(const std::vector<fs::path> &entradas,
                                                bool recursivo) const {
    ResultadoVarredura resultado;

    for (const auto &entrada : entradas) {
        std::error_code erro;
        if (fs::is_directory(entrada, erro)) {
            if (recursivo) {
                percorrer<fs::recursive_directory_iterator>(entrada, resultado);
            } else {
                percorrer<fs::directory_iterator>(entrada, resultado);
            }
        } else if (fs::is_regular_file(entrada, erro)) {
            resultado.arquivos.push_back(entrada);
        } else {
            resultado.avisos.push_back("Nao encontrado: " + entrada.string());
        }
    }

    auto chave = [](const fs::path &caminho) {
        std::error_code erro;
        auto canonico = fs::weakly_canonical(caminho, erro);
        return erro ? caminho : canonico;
    };

    std::set<fs::path> faixas;
    for (const auto &arquivo : resultado.arquivos) {
        for (const auto &faixa : identification::faixas_referenciadas(arquivo)) {
            faixas.insert(chave(faixa));
        }
    }

    std::sort(resultado.arquivos.begin(), resultado.arquivos.end());
    std::set<fs::path> vistos;
    std::erase_if(resultado.arquivos, [&](const fs::path &arquivo) {
        auto canonico = chave(arquivo);
        return faixas.contains(canonico) || !vistos.insert(canonico).second;
    });

    return resultado;
}

} // namespace retroforge::biblioteca
