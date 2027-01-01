#include "Comandos.hpp"

#include "BuildInfo.hpp"

#include <CLI/CLI.hpp>

#include <algorithm>
#include <exception>
#include <iostream>
#include <string>
#include <thread>

using retroforge::cli::Detalhamento;
using retroforge::cli::Opcoes;

namespace {

void opcoes_de_entrada(CLI::App *comando, Opcoes &opcoes) {
    comando->add_option("paths", opcoes.entradas, "Game files or folders")->required();
    comando->add_flag("--no-recursive", opcoes.sem_subpastas, "Do not look into subfolders");
}

void opcoes_de_saida(CLI::App *comando, Opcoes &opcoes) {
    comando->add_option("-o,--output-dir", opcoes.pasta_de_saida,
                        "Destination folder (default: next to the original)");
    comando->add_flag("--overwrite", opcoes.sobrescrever, "Redo files already converted");
}

} // namespace

int main(int argc, char **argv) {
    Opcoes opcoes;
    opcoes.tarefas = std::max(1u, std::thread::hardware_concurrency() / 4);
    bool silencioso = false;
    bool detalhado = false;

    CLI::App app{"RetroForge: identifies and compresses retro game libraries."};
    app.set_version_flag(
        "-V,--version", "RetroForge " + std::string(retroforge::core::BuildInfo::version_string()));
    auto *quiet = app.add_flag("-q,--quiet", silencioso, "Only print results and errors");
    app.add_flag("-v,--verbose", detalhado, "Print details, including converter output")
        ->excludes(quiet);
    app.require_subcommand(1);
    app.footer("Examples:\n"
               "  retroforge estimate ~/Games\n"
               "  retroforge compress ~/Games --output-dir ~/Compressed\n"
               "Original files are never deleted.");

    auto *identify = app.add_subcommand("identify", "Show the console of each file");
    opcoes_de_entrada(identify, opcoes);

    auto *estimate = app.add_subcommand("estimate", "Show the plan and the estimated savings");
    opcoes_de_entrada(estimate, opcoes);
    opcoes_de_saida(estimate, opcoes);

    auto *compress = app.add_subcommand("compress", "Convert games to compressed formats");
    opcoes_de_entrada(compress, opcoes);
    opcoes_de_saida(compress, opcoes);
    compress->add_flag("-n,--dry-run", opcoes.simular, "Show the plan without converting");
    compress->add_flag("-y,--yes", opcoes.confirmado, "Convert without asking for confirmation");
    compress->add_option("-j,--jobs", opcoes.tarefas, "Simultaneous conversions")
        ->check(CLI::Range(1, 64))
        ->capture_default_str();
    compress
        ->add_option("--cpu-limit", opcoes.limite_cpu,
                     "Do not start new conversions above this CPU usage, in % (0 disables)")
        ->check(CLI::Range(0.0, 100.0))
        ->capture_default_str();
    compress->add_option("--log", opcoes.arquivo_de_log, "Append the results to a file");

    auto *hash = app.add_subcommand("hash", "Compute the xxHash (XXH64) of each game");
    opcoes_de_entrada(hash, opcoes);

    auto *metadata = app.add_subcommand(
        "metadata", "Look up each game's official name on Hasheous (uses the internet)");
    opcoes_de_entrada(metadata, opcoes);
    metadata->add_flag("--rename", opcoes.renomear, "Rename recognized single-file games");

    auto *check = app.add_subcommand("check", "Check which converters are installed");

    // Permite -q e -v tambem depois do subcomando.
    for (auto *comando : app.get_subcommands({})) {
        comando->fallthrough();
    }

    if (argc == 1) {
        std::cout << app.help();
        return retroforge::cli::SUCESSO;
    }

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError &erro) {
        return app.exit(erro) == 0 ? retroforge::cli::SUCESSO : retroforge::cli::USO_INCORRETO;
    }

    if (silencioso) {
        opcoes.detalhamento = Detalhamento::Silencioso;
    } else if (detalhado) {
        opcoes.detalhamento = Detalhamento::Detalhado;
    }

    try {
        if (*identify) {
            return retroforge::cli::identificar(opcoes);
        }
        if (*estimate) {
            return retroforge::cli::estimar(opcoes);
        }
        if (*compress) {
            return retroforge::cli::comprimir(opcoes);
        }
        if (*hash) {
            return retroforge::cli::calcular_hashes(opcoes);
        }
        if (*metadata) {
            return retroforge::cli::buscar_metadados(opcoes);
        }
        if (*check) {
            return retroforge::cli::verificar(opcoes);
        }
    } catch (const std::exception &erro) {
        std::cerr << "error: " << erro.what() << "\n";
        return retroforge::cli::FALHA;
    }
    return retroforge::cli::USO_INCORRETO;
}
