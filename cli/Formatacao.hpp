#pragma once

#include <array>
#include <cstdint>
#include <cstdio>
#include <string>

namespace retroforge::cli {

inline std::string formatar_tamanho(std::uintmax_t bytes) {
    constexpr std::array<const char *, 5> UNIDADES = {"B", "KB", "MB", "GB", "TB"};
    double valor = static_cast<double>(bytes);
    size_t unidade = 0;
    while (valor >= 1024.0 && unidade + 1 < UNIDADES.size()) {
        valor /= 1024.0;
        ++unidade;
    }

    char texto[32];
    std::snprintf(texto, sizeof(texto), unidade == 0 ? "%.0f %s" : "%.1f %s", valor,
                  UNIDADES[unidade]);
    return texto;
}

} // namespace retroforge::cli
