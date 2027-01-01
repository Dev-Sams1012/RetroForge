#include "retroforge/io/ArquivoMapeado.hpp"

#include <algorithm>
#include <fcntl.h>
#include <stdexcept>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace retroforge::io {

ArquivoMapeado::ArquivoMapeado(const std::string &caminho, std::size_t tamanho_maximo) {
    int descritor = open(caminho.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    if (descritor < 0) {
        throw std::runtime_error("could not open " + caminho);
    }

    struct stat informacoes {};
    if (fstat(descritor, &informacoes) != 0 || !S_ISREG(informacoes.st_mode)) {
        close(descritor);
        throw std::runtime_error("not a regular file: " + caminho);
    }

    tamanho_ = std::min(static_cast<std::size_t>(informacoes.st_size), tamanho_maximo);
    if (tamanho_ > 0) {
        void *mapa = mmap(nullptr, tamanho_, PROT_READ, MAP_PRIVATE, descritor, 0);
        if (mapa == MAP_FAILED) {
            close(descritor);
            throw std::runtime_error("could not map " + caminho);
        }
        inicio_ = static_cast<const std::uint8_t *>(mapa);
    }
    close(descritor);
}

ArquivoMapeado::~ArquivoMapeado() {
    if (inicio_) {
        munmap(const_cast<std::uint8_t *>(inicio_), tamanho_);
    }
}

} // namespace retroforge::io
