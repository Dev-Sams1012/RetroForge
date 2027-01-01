#include "retroforge/scraping/XxHashCalculator.hpp"

#include "scraping/LeituraEmBlocos.hpp"

#include <cstdio>
#include <memory>
#include <xxhash.h>

namespace retroforge::scraping {

std::string XxHashCalculator::calcular(const std::filesystem::path &caminho) const {
    std::unique_ptr<XXH64_state_t, decltype(&XXH64_freeState)> estado(XXH64_createState(),
                                                                      &XXH64_freeState);
    XXH64_reset(estado.get(), 0);
    ler_em_blocos(caminho, [&](const char *dados, std::size_t tamanho) {
        XXH64_update(estado.get(), dados, tamanho);
    });

    char texto[17];
    std::snprintf(texto, sizeof(texto), "%016llx",
                  static_cast<unsigned long long>(XXH64_digest(estado.get())));
    return texto;
}

} // namespace retroforge::scraping
