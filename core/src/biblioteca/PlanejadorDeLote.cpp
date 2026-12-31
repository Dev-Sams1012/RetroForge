#include "retroforge/biblioteca/PlanejadorDeLote.hpp"

#include "retroforge/identification/Extensao.hpp"
#include "retroforge/identification/FolhaDeFaixas.hpp"

#include <set>
#include <system_error>

namespace retroforge::biblioteca {

namespace fs = std::filesystem;
using models::Console;

namespace {

std::uintmax_t tamanho_de(const fs::path &arquivo) {
    std::error_code erro;
    auto tamanho = fs::file_size(arquivo, erro);
    return erro ? 0 : tamanho;
}

// chdman so' aceita imagens cruas (.bin/.img) acompanhadas de .cue.
bool exige_folha(Console console, const fs::path &arquivo) {
    auto extensao = identification::extensao_minuscula(arquivo);
    bool disco = console == Console::PS1 || console == Console::PS2 || console == Console::SegaCD ||
                 console == Console::Saturn;
    return disco && (extensao == ".bin" || extensao == ".img");
}

} // namespace

std::vector<ItemDoPlano> PlanejadorDeLote::planejar(const std::vector<fs::path> &arquivos,
                                                    const OpcoesDoPlano &opcoes) const {
    std::vector<ItemDoPlano> plano;
    std::set<fs::path> destinos;

    for (const auto &arquivo : arquivos) {
        ItemDoPlano item;
        item.origem = arquivo;
        item.console = identificador_.identify(arquivo);
        item.tamanho_original = tamanho_de(arquivo);

        bool faixa_ausente = false;
        for (const auto &faixa : identification::faixas_referenciadas(arquivo)) {
            std::error_code erro;
            faixa_ausente |= !fs::is_regular_file(faixa, erro);
            item.tamanho_original += tamanho_de(faixa);
        }
        item.tamanho_estimado = item.tamanho_original;

        const auto *estrategia = roteador_.estrategia_para(item.console);

        if (compression::bloqueado_por_seguranca(item.console)) {
            item.situacao = Situacao::Bloqueado;
        } else if (!estrategia) {
            item.situacao = Situacao::NaoReconhecido;
        } else if (faixa_ausente) {
            item.situacao = Situacao::FaixaAusente;
        } else if (exige_folha(item.console, arquivo)) {
            item.situacao = Situacao::FaltaFolhaDeFaixas;
        } else {
            item.destino = opcoes.pasta_de_saida.empty()
                               ? arquivo
                               : opcoes.pasta_de_saida / arquivo.filename();
            item.destino.replace_extension(estrategia->extensao_saida());

            std::error_code erro;
            if (!destinos.insert(item.destino.lexically_normal()).second) {
                item.situacao = Situacao::DestinoRepetido;
            } else if (fs::exists(item.destino, erro) && !opcoes.sobrescrever) {
                item.situacao = Situacao::DestinoExistente;
            } else {
                item.situacao = Situacao::Pronto;
                item.tamanho_estimado = estimador_.estimar(item.console, item.tamanho_original);
            }
        }

        plano.push_back(std::move(item));
    }

    return plano;
}

} // namespace retroforge::biblioteca
