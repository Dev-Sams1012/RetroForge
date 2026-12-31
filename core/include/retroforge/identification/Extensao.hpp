#pragma once

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace retroforge::identification {

inline std::string extensao_minuscula(const std::filesystem::path &caminho) {
    std::string extensao = caminho.extension().string();
    std::transform(extensao.begin(), extensao.end(), extensao.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return extensao;
}

} // namespace retroforge::identification
