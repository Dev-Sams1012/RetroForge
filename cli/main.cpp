#include "Comandos.hpp"

#include "BuildInfo.hpp"

#include <CLI/CLI.hpp>

#include <algorithm>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

using retroforge::cli::Opcoes;

namespace {

void opcoes_de_entrada(CLI::App *comando, Opcoes &opcoes) {
    comando->add_option("caminhos", opcoes.entradas, "Arquivos ou pastas de jogos")->required();
    comando->add_flag("--sem-subpastas", opcoes.sem_subpastas, "Nao entrar em subpastas");
}

void opcoes_de_saida(CLI::App *comando, Opcoes &opcoes) {
    comando->add_option("-o,--saida", opcoes.pasta_de_saida,
                        "Pasta de destino (padrao: ao lado do original)");
    comando->add_flag("--sobrescrever", opcoes.sobrescrever, "Refazer arquivos ja convertidos");
}

} // namespace

int main(int argc, char **argv) {
    Opcoes opcoes;
    opcoes.tarefas = std::max(1u, std::thread::hardware_concurrency() / 4);

    CLI::App app{"RetroForge: identifica e compacta bibliotecas de jogos retro."};
    app.option_defaults()->group("Opcoes");
    app.set_help_flag("-h,--help", "Mostra esta ajuda");
    app.get_formatter()->label("OPTIONS", "Opcoes");
    app.failure_message([](const CLI::App *, const CLI::Error &erro) {
        return std::string("erro: ") + erro.what() + "\nUse --help para ver as opcoes.\n";
    });
    app.get_formatter()->label("POSITIONALS", "Argumentos");
    app.get_formatter()->label("SUBCOMMAND", "COMANDO");
    app.get_formatter()->label("REQUIRED", "obrigatorio");
    app.get_formatter()->label("Usage", "Uso");
    app.set_version_flag("-v,--version",
                         "RetroForge " + std::string(retroforge::core::BuildInfo::version_string()),
                         "Mostra a versao");
    app.require_subcommand(1);
    app.footer("Exemplos:\n"
               "  retroforge estimar ~/Jogos\n"
               "  retroforge comprimir ~/Jogos --saida ~/Compactados\n"
               "Os arquivos originais nunca sao apagados.");

    auto *identificar = app.add_subcommand("identificar", "Mostra o console de cada arquivo");
    identificar->group("Comandos");
    opcoes_de_entrada(identificar, opcoes);

    auto *estimar = app.add_subcommand("estimar", "Mostra o plano e a economia estimada");
    estimar->group("Comandos");
    opcoes_de_entrada(estimar, opcoes);
    opcoes_de_saida(estimar, opcoes);

    auto *comprimir = app.add_subcommand("comprimir", "Converte os jogos para formatos compactos");
    comprimir->group("Comandos");
    opcoes_de_entrada(comprimir, opcoes);
    opcoes_de_saida(comprimir, opcoes);
    comprimir->add_flag("-n,--simular", opcoes.simular, "Mostrar o plano sem converter nada");
    comprimir->add_option("-j,--tarefas", opcoes.tarefas, "Conversoes simultaneas")
        ->check(CLI::Range(1, 64))
        ->capture_default_str();
    comprimir
        ->add_option("--limite-cpu", opcoes.limite_cpu,
                     "Nao iniciar novas conversoes acima deste uso de CPU, em % (0 desativa)")
        ->check(CLI::Range(0.0, 100.0))
        ->capture_default_str();

    comprimir->add_option("--log", opcoes.arquivo_de_log, "Registrar o resultado em um arquivo");

    auto *verificar = app.add_subcommand("verificar", "Confere os conversores instalados");
    verificar->group("Comandos");

    for (auto *comando : app.get_subcommands({})) {
        comando->get_help_ptr()->group("Opcoes");
    }

    auto *hash = app.add_subcommand("hash", "Calcula o xxHash (XXH64) de cada jogo");
    hash->group("Comandos");
    opcoes_de_entrada(hash, opcoes);
    hash->get_help_ptr()->group("Opcoes");

    auto *metadados = app.add_subcommand(
        "metadados", "Busca o nome oficial de cada jogo no Hasheous (usa a internet)");
    metadados->group("Comandos");
    opcoes_de_entrada(metadados, opcoes);
    metadados->get_help_ptr()->group("Opcoes");
    metadados->add_flag("--renomear", opcoes.renomear,
                        "Renomear os jogos de arquivo unico reconhecidos");

    if (argc == 1) {
        std::cout << app.help();
        return retroforge::cli::SUCESSO;
    }

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError &erro) {
        return app.exit(erro) == 0 ? retroforge::cli::SUCESSO : retroforge::cli::USO_INCORRETO;
    }

    try {
        if (*identificar) {
            return retroforge::cli::identificar(opcoes);
        }
        if (*estimar) {
            return retroforge::cli::estimar(opcoes);
        }
        if (*comprimir) {
            return retroforge::cli::comprimir(opcoes);
        }
        if (*hash) {
            return retroforge::cli::calcular_hashes(opcoes);
        }
        if (*metadados) {
            return retroforge::cli::buscar_metadados(opcoes);
        }
        if (*verificar) {
            return retroforge::cli::verificar();
        }
    } catch (const std::exception &erro) {
        std::cerr << "erro: " << erro.what() << "\n";
        return retroforge::cli::FALHA;
    }
    return retroforge::cli::USO_INCORRETO;
}
