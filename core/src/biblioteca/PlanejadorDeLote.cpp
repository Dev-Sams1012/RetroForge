#include "retroforge/biblioteca/PlanejadorDeLote.hpp"

#include "retroforge/identification/Extensao.hpp"
#include "retroforge/identification/FolhaDeFaixas.hpp"

#include <algorithm>
#include <cctype>
#include <set>
#include <system_error>

namespace retroforge::biblioteca {

namespace fs = std::filesystem;
using models::Console;

namespace {

// chdman so' aceita imagens cruas (.bin/.img) acompanhadas de .cue.
bool exige_folha(Console console, const fs::path &arquivo) {
    auto extensao = identification::extensao_minuscula(arquivo);
    bool disco = console == Console::PS1 || console == Console::PS2 || console == Console::SegaCD ||
                 console == Console::Saturn;
    return disco && (extensao == ".bin" || extensao == ".img");
}

std::string aviso_para(Console console, const fs::path &arquivo) {
    std::string nome = arquivo.filename().string();
    std::transform(nome.begin(), nome.end(), nome.begin(),
                   [](unsigned char c) { return std::isalnum(c) ? std::tolower(c) : ' '; });

    if (console == Console::PSP && nome.find("god of war") != std::string::npos) {
        return "jogo pesado: em PSP real ou aparelho fraco, .cso pode causar engasgos";
    }
    if (console == Console::GameCube || console == Console::Wii) {
        return "o .rvz descarta o preenchimento inutil do disco; emuladores compativeis: Dolphin";
    }
    return {};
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

        bool faixa_ausente = false;
        for (const auto &faixa : identification::faixas_referenciadas(arquivo)) {
            std::error_code erro;
            faixa_ausente |= !fs::is_regular_file(faixa, erro);
        }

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
            }
        }

        if (item.situacao == Situacao::Pronto) {
            item.aviso = aviso_para(item.console, arquivo);
        }
        plano.push_back(std::move(item));
    }

    std::vector<estimation::ItemParaEstimativa> itens;
    for (const auto &item : plano) {
        itens.push_back({item.origem, item.console});
    }
    estimation::BatchStorageEstimator estimador(4);
    const auto estimativas = estimador.estimar_lote(itens);
    for (std::size_t i = 0; i < plano.size(); ++i) {
        plano[i].tamanho_original = estimativas[i].tamanho_original;
        plano[i].tamanho_estimado = plano[i].situacao == Situacao::Pronto
                                        ? estimativas[i].tamanho_estimado
                                        : estimativas[i].tamanho_original;
    }

    return plano;
}

} // namespace retroforge::biblioteca
