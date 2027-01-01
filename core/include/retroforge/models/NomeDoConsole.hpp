#pragma once

#include "retroforge/models/Console.hpp"

#include <string_view>

namespace retroforge::models {

constexpr std::string_view nome_do_console(Console console) {
    switch (console) {
    case Console::Dreamcast:
        return "Dreamcast";
    case Console::DreamcastModificado:
        return "Dreamcast (CDI)";
    case Console::GameCube:
        return "GameCube";
    case Console::Genesis:
        return "Mega Drive";
    case Console::PS1:
        return "PS1";
    case Console::PS2:
        return "PS2";
    case Console::PSP_PBP:
        return "PSP (PBP)";
    case Console::PSP:
        return "PSP";
    case Console::Saturn:
        return "Saturn";
    case Console::SegaCD:
        return "Sega CD";
    case Console::SNES:
        return "SNES";
    case Console::Wii:
        return "Wii";
    case Console::Desconhecido:
        break;
    }
    return "Desconhecido";
}

} // namespace retroforge::models
