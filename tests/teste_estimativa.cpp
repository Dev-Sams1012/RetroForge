#include "Teste.hpp"

#include "retroforge/compression/CompressionRouter.hpp"
#include "retroforge/estimation/BatchStorageEstimator.hpp"
#include "retroforge/estimation/StorageEstimator.hpp"
#include "retroforge/scraping/Sha1Calculator.hpp"
#include "retroforge/scraping/XxHashCalculator.hpp"

#include <openssl/sha.h>
#include <xxhash.h>

#include <cstdio>
#include <memory>
#include <utility>

using namespace retroforge;
using models::Console;

namespace {

void estimativa_por_console() {
    const estimation::StorageEstimator estimador;
    const std::pair<Console, std::uintmax_t> esperados[] = {
        {Console::PS1, 600},          {Console::PS2, 600},
        {Console::SegaCD, 600},       {Console::Saturn, 600},
        {Console::Dreamcast, 600},    {Console::GameCube, 700},
        {Console::Wii, 700},          {Console::PSP, 700},
        {Console::SNES, 950},         {Console::Genesis, 950},
        {Console::PSP_PBP, 1000},     {Console::DreamcastModificado, 1000},
        {Console::Desconhecido, 1000}};
    for (const auto &[console, estimado] : esperados) {
        const auto resultado = estimador.estimar(console, 1000);
        VERIFICAR(resultado.tamanho_original == 1000);
        VERIFICAR(resultado.tamanho_estimado == estimado);
    }
    VERIFICAR(estimador.estimar(Console::PS1, 0).tamanho_estimado == 0);
}

void estimativa_em_lote() {
    DiretorioTemporario dir;
    const auto sfc = dir.escrever("jogo.sfc", std::string(100, 'x'));
    dir.escrever("jogo (1).bin", std::string(300, 'x'));
    dir.escrever("jogo (2).bin", std::string(500, 'x'));
    const std::string folha = "FILE \"jogo (1).bin\" BINARY\n  TRACK 01 MODE2/2352\n"
                              "FILE \"jogo (2).bin\" BINARY\n  TRACK 02 AUDIO\n";
    const auto cue = dir.escrever("jogo.cue", folha);

    estimation::BatchStorageEstimator estimador(3);
    const auto resultados = estimador.estimar_lote({{cue, Console::PS1},
                                                    {dir.caminho / "nao-existe.iso", Console::PS2},
                                                    {sfc, Console::SNES}});

    // Na ordem da entrada; a folha soma as faixas.
    VERIFICAR(resultados.size() == 3);
    VERIFICAR(resultados[0].tamanho_original == folha.size() + 800);
    VERIFICAR(resultados[1].tamanho_original == 0);
    VERIFICAR(resultados[2].tamanho_original == 100);
    VERIFICAR(resultados[2].tamanho_estimado == 95);
    VERIFICAR(estimador.estimar_lote({}).empty());
}

template <typename Bytes> std::string em_hexadecimal(const Bytes &bytes) {
    std::string texto;
    for (unsigned char byte : bytes) {
        char par[3];
        std::snprintf(par, sizeof(par), "%02x", byte);
        texto += par;
    }
    return texto;
}

// Os calculadores leem em blocos; o resultado deve ser o mesmo de uma passada so'.
void hash_em_varios_blocos() {
    DiretorioTemporario dir;
    std::string conteudo(9 * 1024 * 1024 + 123, '\0');
    for (std::size_t i = 0; i < conteudo.size(); ++i) {
        conteudo[i] = static_cast<char>((i * 31 + (i >> 16)) & 0xFF);
    }
    const auto arquivo = dir.escrever("grande.bin", conteudo);

    unsigned char digest[SHA_DIGEST_LENGTH];
    SHA1(reinterpret_cast<const unsigned char *>(conteudo.data()), conteudo.size(), digest);
    VERIFICAR(scraping::Sha1Calculator{}.calcular(arquivo) == em_hexadecimal(digest));

    char esperado[17];
    std::snprintf(esperado, sizeof(esperado), "%016llx",
                  static_cast<unsigned long long>(XXH64(conteudo.data(), conteudo.size(), 0)));
    VERIFICAR(scraping::XxHashCalculator{}.calcular(arquivo) == esperado);
}

class EstrategiaSemFerramenta : public compression::ICompressionStrategy {
  public:
    bool comprimir(const std::shared_ptr<models::ConversionJob> &,
                   const std::filesystem::path &) override {
        ++chamadas;
        return true;
    }
    std::string extensao_saida() const override { return ".chd"; }
    std::string nome_ferramenta() const override { return "ferramenta-inexistente"; }
    bool disponivel() const override { return false; }
    int chamadas = 0;
};

void ferramenta_externa_ausente() {
    DiretorioTemporario dir;
    const auto origem = dir.escrever("jogo.iso", "dados");
    auto estrategia = std::make_shared<EstrategiaSemFerramenta>();
    compression::CompressionRouter roteador;
    roteador.register_strategy(Console::PS2, estrategia);

    auto job = std::make_shared<models::ConversionJob>(origem.string(), Console::PS2);
    VERIFICAR(roteador.rotear(job) == compression::ResultadoRoteamento::FerramentaAusente);
    VERIFICAR(estrategia->chamadas == 0);
    VERIFICAR(job->mensagem_erro().find("ferramenta-inexistente") != std::string::npos);
    VERIFICAR(!std::filesystem::exists(dir.caminho / "jogo.chd"));
}

} // namespace

int main() {
    estimativa_por_console();
    estimativa_em_lote();
    hash_em_varios_blocos();
    ferramenta_externa_ausente();
    return falhas == 0 ? 0 : 1;
}
