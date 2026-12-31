#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace retroforge::process {

// Procura um programa nos diretorios do PATH.
std::optional<std::filesystem::path> localizar_executavel(const std::string &nome);

} // namespace retroforge::process
