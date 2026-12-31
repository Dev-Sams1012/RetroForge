#pragma once

#include <filesystem>
#include <vector>

namespace retroforge::identification {

// Arquivos de faixa citados por uma folha .cue ou .gdi, na ordem em que aparecem.
std::vector<std::filesystem::path> faixas_referenciadas(const std::filesystem::path &folha);

} // namespace retroforge::identification
