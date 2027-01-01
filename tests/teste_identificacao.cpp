#include "Teste.hpp"

#include "retroforge/bootstrap/IdentificationEngineFactory.hpp"

using retroforge::models::Console;

namespace {

std::string imagem(size_t offset, const std::string &assinatura) {
    std::string dados(4096, '\0');
    dados.replace(offset, assinatura.size(), assinatura);
    return dados;
}

} // namespace

int main() {
    DiretorioTemporario pasta;
    auto motor = retroforge::bootstrap::IdentificationEngineFactory::criar();
    auto identificar = [&](const std::string &nome, const std::string &conteudo) {
        return motor.identify(pasta.escrever(nome, conteudo));
    };

    VERIFICAR(identificar("gc.iso", imagem(0x1C, "\xC2\x33\x9F\x3D")) == Console::GameCube);
    VERIFICAR(identificar("wii.iso", imagem(0x18, "\x5D\x1C\x9E\xA3")) == Console::Wii);
    VERIFICAR(identificar("vazio.iso", "") == Console::Desconhecido);
    VERIFICAR(identificar("ps1.bin", imagem(100, "SYSTEM.CNF BOOT = x")) == Console::PS1);
    VERIFICAR(identificar("ps2.iso", imagem(100, "SYSTEM.CNF BOOT2 = x")) == Console::PS2);
    VERIFICAR(identificar("psp.iso", imagem(200, "UMD_DATA.BIN")) == Console::PSP);
    VERIFICAR(identificar("EBOOT.PBP", imagem(0, std::string("\0PBP", 4))) == Console::PSP_PBP);
    VERIFICAR(identificar("sat.bin", imagem(16, "SEGA SEGASATURN")) == Console::Saturn);
    auto sega_cd = imagem(0, "SEGADISCSYSTEM");
    sega_cd.replace(0x100, 15, "SEGA MEGA DRIVE");
    VERIFICAR(identificar("scd.iso", sega_cd) == Console::SegaCD);
    VERIFICAR(identificar("md.md", imagem(0x100, "SEGA MEGA DRIVE")) == Console::Genesis);
    VERIFICAR(identificar("JOGO.SFC", "rom") == Console::SNES);
    VERIFICAR(identificar("DISCO.GDI", "1") == Console::Dreamcast);
    VERIFICAR(identificar("hack.CDI", "x") == Console::DreamcastModificado);
    VERIFICAR(identificar("Jogo (Disc 1).bin", imagem(100, "SYSTEM.CNF")) == Console::PS1);
    VERIFICAR(identificar("aspas.cue", "FILE \"Jogo (Disc 1).bin\" BINARY\r\n") == Console::PS1);
    VERIFICAR(identificar("sem.cue", "FILE sat.bin BINARY\n") == Console::Saturn);
    VERIFICAR(identificar("texto.md", "# leia-me") == Console::Desconhecido);
    VERIFICAR(motor.identify(pasta.caminho / "nao-existe.iso") == Console::Desconhecido);

    return falhas == 0 ? 0 : 1;
}
