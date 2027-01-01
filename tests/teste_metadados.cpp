#include "Teste.hpp"

#include "retroforge/scraping/BatchHashScanner.hpp"
#include "retroforge/scraping/MetadataScraperClient.hpp"
#include "retroforge/scraping/Sha1Calculator.hpp"
#include "retroforge/scraping/XxHashCalculator.hpp"

#include <memory>

using namespace retroforge::scraping;

int main() {
    DiretorioTemporario pasta;
    auto abc = pasta.escrever("abc.bin", "abc");
    auto vazio = pasta.escrever("vazio.bin", "");

    VERIFICAR(Sha1Calculator{}.calcular(abc) == "a9993e364706816aba3e25717850c26c9cd0d89d");
    VERIFICAR(XxHashCalculator{}.calcular(vazio) == "ef46db3751d8e999");

    BatchHashScanner leitor(std::make_unique<XxHashCalculator>(), 4);
    auto hashes = leitor.hashear_lote({abc, vazio, pasta.caminho / "nada"});
    VERIFICAR(hashes.size() == 2);
    VERIFICAR(hashes[abc.string()] != hashes[vazio.string()]);

    auto achado = interpretar_resposta(
        R"({"name":"Jogo","platform":{"name":"PS2"},"signature":{"rom":{"name":"Jogo (USA).iso"}}})");
    VERIFICAR(achado && achado->hash_reconhecida);
    VERIFICAR(achado->nome_oficial == "Jogo (USA).iso");
    VERIFICAR(achado->plataforma == "PS2");
    VERIFICAR(!interpretar_resposta("nao e json"));
    VERIFICAR(!interpretar_resposta("{}")->hash_reconhecida);

    // Porta sem servidor: falha de rede, distinta de "desconhecido".
    MetadataScraperClient cliente(std::make_unique<Sha1Calculator>(), "http://127.0.0.1:9");
    VERIFICAR(!cliente.buscar_metadados(abc));

    return falhas == 0 ? 0 : 1;
}
