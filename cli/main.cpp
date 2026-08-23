#include "retroforge/batch/BatchConversionManager.hpp"
#include "retroforge/bootstrap/CompressionEngineFactory.hpp"
#include "retroforge/bootstrap/IdentificationEngineFactory.hpp"
#include "retroforge/concurrency/monitors/LinuxProcStatCpuMonitor.hpp"
#include "retroforge/models/ConversionJob.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using namespace retroforge;

std::string nome_do_console(models::Console c) {
    switch (c) {
    case models::Console::PS1:
        return "PS1";
    case models::Console::PS2:
        return "PS2";
    case models::Console::PSP:
        return "PSP";
    case models::Console::PSP_PBP:
        return "PSP (EBOOT.PBP)";
    case models::Console::GameCube:
        return "GameCube";
    case models::Console::Dreamcast:
        return "Dreamcast (Limpo)";
    case models::Console::DreamcastModificado:
        return "Dreamcast (Modificado)";
    case models::Console::Genesis:
        return "Mega Drive / Genesis";
    case models::Console::SNES:
        return "SNES";
    case models::Console::SegaCD:
        return "Sega CD";
    case models::Console::Saturn:
        return "Sega Saturn";
    case models::Console::Desconhecido:
        return "Desconhecido";
    default:
        return "Outro";
    }
}

int main() {
    auto identificador = bootstrap::IdentificationEngineFactory::criar();
    auto roteador = bootstrap::CompressionEngineFactory::criar();

    auto monitor_cpu = std::make_shared<concurrency::monitors::LinuxProcStatCpuMonitor>();

    auto num_threads = std::thread::hardware_concurrency();

    double limiar_throttle_percentual = 95.0;

    batch::BatchConversionManager gerenciador(roteador, num_threads, monitor_cpu,
                                              limiar_throttle_percentual);

    std::vector<std::string> arquivos_para_testar = {};

    std::cout << "============================================\n";
    std::cout << " PROTÓTIPO FUNCIONAL - MAIN RETROFORGE \n";
    std::cout << " (Thread Pool: " << num_threads
              << " workers, Auto-Throttle: " << limiar_throttle_percentual << ")\n";
    std::cout << "============================================\n\n";

    for (const auto &caminho : arquivos_para_testar) {
        std::cout << "[ARQUIVO] " << caminho << "\n";

        auto console = identificador.identify(caminho);
        std::cout << "  -> Identificado como: " << nome_do_console(console) << "\n";

        if (console == models::Console::Desconhecido) {
            std::cout << "  -> Ignorando arquivo. Nao reconhecido pelos detectores.\n\n";
            continue;
        }

        auto job = std::make_shared<models::ConversionJob>(caminho, console);
        gerenciador.adicionar_job(job);

        std::cout << "  -> Job enfileirado para conversao em paralelo.\n\n";
    }

    std::cout << "Aguardando conclusao de todos os jobs enfileirados...\n";
    gerenciador.aguardar_conclusao();
    std::cout << "Todos os jobs foram processados.\n";

    return 0;
}