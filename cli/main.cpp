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
    app.set_version_flag(
        "-v,--version", "RetroForge " + std::string(retroforge::core::BuildInfo::version_string()));
    app.require_subcommand(1);
    app.footer("Exemplos:\n"
               "  retroforge estimar ~/Jogos\n"
               "  retroforge comprimir ~/Jogos --saida ~/Compactados\n"
               "Os arquivos originais nunca sao apagados.");

    auto *identificar = app.add_subcommand("identificar", "Mostra o console de cada arquivo");
    opcoes_de_entrada(identificar, opcoes);

    auto *estimar = app.add_subcommand("estimar", "Mostra o plano e a economia estimada");
    opcoes_de_entrada(estimar, opcoes);
    opcoes_de_saida(estimar, opcoes);

    auto *comprimir = app.add_subcommand("comprimir", "Converte os jogos para formatos compactos");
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

    auto *verificar = app.add_subcommand("verificar", "Confere os conversores instalados");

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
        if (*verificar) {
            return retroforge::cli::verificar();
        }
    } catch (const std::exception &erro) {
        std::cerr << "erro: " << erro.what() << "\n";
        return retroforge::cli::FALHA;
    }
    return retroforge::cli::USO_INCORRETO;
}
