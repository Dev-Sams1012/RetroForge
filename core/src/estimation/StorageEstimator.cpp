#include "retroforge/estimation/StorageEstimator.hpp"

namespace retroforge::estimation {

using models::Console;

EstimativaArmazenamento StorageEstimator::estimar(Console console,
                                                  std::uintmax_t tamanho_original) const {
    double fracao = 1.0;
    switch (console) {
    case Console::PS1:
    case Console::PS2:
    case Console::SegaCD:
    case Console::Saturn:
    case Console::Dreamcast:
        fracao = 0.60;
        break;
    case Console::GameCube:
    case Console::Wii:
    case Console::PSP:
        fracao = 0.70;
        break;
    case Console::SNES:
    case Console::Genesis:
        fracao = 0.95;
        break;
    case Console::DreamcastModificado:
    case Console::PSP_PBP:
    case Console::Desconhecido:
        break;
    }
    return {tamanho_original,
            static_cast<std::uintmax_t>(static_cast<double>(tamanho_original) * fracao)};
}

} // namespace retroforge::estimation
