#include "Teste.hpp"

#include "retroforge/biblioteca/PlanejadorDeLote.hpp"
#include "retroforge/biblioteca/VarredorDeBiblioteca.hpp"
#include "retroforge/bootstrap/CompressionEngineFactory.hpp"
#include "retroforge/bootstrap/IdentificationEngineFactory.hpp"

using namespace retroforge;
using biblioteca::Situacao;

int main() {
    DiretorioTemporario pasta;
    pasta.escrever("ps1/jogo.bin", "SYSTEM.CNF" + std::string(990, '\0'));
    pasta.escrever("ps1/jogo.cue", "FILE \"jogo.bin\" BINARY\n");
    pasta.escrever("solto.bin", "SYSTEM.CNF");
    pasta.escrever("snes/a.sfc", "rom");
    pasta.escrever("snes/a.smc", "rom");
    pasta.escrever("quebrado.gdi", "1\n1 0 4 2352 sumiu.bin 0\n");
    pasta.escrever("notas.txt", "x");
    pasta.escrever(".oculta/b.sfc", "rom");

    biblioteca::VarredorDeBiblioteca varredor;
    VERIFICAR(varredor.varrer({pasta.caminho}, false).arquivos.size() == 2);

    auto varredura = varredor.varrer({pasta.caminho, pasta.caminho / "snes"}, true);
    VERIFICAR(varredura.arquivos.size() == 5);
    VERIFICAR(!varredor.varrer({pasta.caminho / "nada"}, true).avisos.empty());

    auto identificador = bootstrap::IdentificationEngineFactory::criar();
    auto roteador = bootstrap::CompressionEngineFactory::criar();
    biblioteca::PlanejadorDeLote planejador(identificador, roteador);

    auto situacao = [](const std::vector<biblioteca::ItemDoPlano> &plano, const std::string &nome) {
        for (const auto &item : plano) {
            if (item.origem.filename() == nome) {
                return item.situacao;
            }
        }
        return Situacao::NaoReconhecido;
    };

    auto plano = planejador.planejar(varredura.arquivos, {});
    VERIFICAR(situacao(plano, "jogo.cue") == Situacao::Pronto);
    VERIFICAR(situacao(plano, "solto.bin") == Situacao::FaltaFolhaDeFaixas);
    VERIFICAR(situacao(plano, "a.sfc") == Situacao::Pronto);
    VERIFICAR(situacao(plano, "a.smc") == Situacao::DestinoRepetido);
    VERIFICAR(situacao(plano, "quebrado.gdi") == Situacao::FaixaAusente);
    for (const auto &item : plano) {
        if (item.origem.filename() == "jogo.cue") {
            VERIFICAR(item.tamanho_original > 1000);
            VERIFICAR(item.tamanho_estimado < item.tamanho_original);
        }
    }

    pasta.escrever("snes/a.zip", "ja existe");
    plano = planejador.planejar({pasta.caminho / "snes/a.sfc"}, {});
    VERIFICAR(plano.front().situacao == Situacao::DestinoExistente);

    return falhas == 0 ? 0 : 1;
}
