#include "retroforge/scraping/Sha1Calculator.hpp"

#include "scraping/LeituraEmBlocos.hpp"

#include <memory>
#include <openssl/evp.h>

namespace retroforge::scraping {

std::string Sha1Calculator::calcular(const std::filesystem::path &caminho) const {
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> estado(EVP_MD_CTX_new(),
                                                                   &EVP_MD_CTX_free);
    EVP_DigestInit_ex(estado.get(), EVP_sha1(), nullptr);
    ler_em_blocos(caminho, [&](const char *dados, std::size_t tamanho) {
        EVP_DigestUpdate(estado.get(), dados, tamanho);
    });

    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int tamanho = 0;
    EVP_DigestFinal_ex(estado.get(), digest, &tamanho);

    constexpr char HEXADECIMAL[] = "0123456789abcdef";
    std::string texto;
    for (unsigned int i = 0; i < tamanho; ++i) {
        texto += HEXADECIMAL[digest[i] >> 4];
        texto += HEXADECIMAL[digest[i] & 0x0F];
    }
    return texto;
}

} // namespace retroforge::scraping
