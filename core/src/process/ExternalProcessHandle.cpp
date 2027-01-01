#include "retroforge/process/ExternalProcessHandle.hpp"

#include <array>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <spawn.h>
#include <stdexcept>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

extern char **environ;

namespace retroforge::process {

ExternalProcessHandle::ExternalProcessHandle(const std::vector<std::string> &argumentos) {
    if (argumentos.empty()) {
        throw std::runtime_error("empty command");
    }

    int canal[2];
    if (pipe2(canal, O_CLOEXEC) != 0) {
        throw std::runtime_error("could not create pipe");
    }

    std::vector<char *> argv;
    argv.reserve(argumentos.size() + 1);
    for (const auto &argumento : argumentos) {
        argv.push_back(const_cast<char *>(argumento.c_str()));
    }
    argv.push_back(nullptr);

    posix_spawn_file_actions_t acoes;
    posix_spawn_file_actions_init(&acoes);
    posix_spawn_file_actions_addopen(&acoes, STDIN_FILENO, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_adddup2(&acoes, canal[1], STDOUT_FILENO);
    posix_spawn_file_actions_adddup2(&acoes, canal[1], STDERR_FILENO);

    // Grupo proprio: o Ctrl+C do terminal chega so' ao RetroForge, que cancela
    // os filhos e remove as saidas parciais.
    posix_spawnattr_t atributos;
    posix_spawnattr_init(&atributos);
    posix_spawnattr_setflags(&atributos, POSIX_SPAWN_SETPGROUP);
    posix_spawnattr_setpgroup(&atributos, 0);

    int erro = posix_spawnp(&pid_, argv[0], &acoes, &atributos, argv.data(), environ);

    posix_spawnattr_destroy(&atributos);
    posix_spawn_file_actions_destroy(&acoes);
    close(canal[1]);

    if (erro != 0) {
        close(canal[0]);
        throw std::runtime_error("could not start " + argumentos[0] + ": " + std::strerror(erro));
    }

    descritor_ = canal[0];
}

ExternalProcessHandle::~ExternalProcessHandle() {
    encerrar();
    if (descritor_ >= 0) {
        close(descritor_);
    }
}

bool ExternalProcessHandle::extrair_linha(std::string &linha_destino) {
    auto fim = pendente_.find_first_of("\r\n");
    if (fim == std::string::npos) {
        return false;
    }
    linha_destino = pendente_.substr(0, fim);
    pendente_.erase(0, fim + 1);
    return true;
}

Leitura ExternalProcessHandle::ler_linha(std::string &linha_destino,
                                         std::chrono::milliseconds espera) {
    if (extrair_linha(linha_destino)) {
        return Leitura::Linha;
    }

    pollfd monitorado{descritor_, POLLIN, 0};
    if (poll(&monitorado, 1, static_cast<int>(espera.count())) <= 0) {
        return Leitura::SemDados;
    }

    std::array<char, 4096> buffer{};
    ssize_t lidos = read(descritor_, buffer.data(), buffer.size());

    if (lidos < 0 && errno == EINTR) {
        return Leitura::SemDados;
    }

    if (lidos <= 0) {
        if (pendente_.empty()) {
            return Leitura::Fim;
        }
        linha_destino = std::move(pendente_);
        pendente_.clear();
        return Leitura::Linha;
    }

    pendente_.append(buffer.data(), static_cast<size_t>(lidos));
    return extrair_linha(linha_destino) ? Leitura::Linha : Leitura::SemDados;
}

int ExternalProcessHandle::esperar() {
    if (pid_ <= 0) {
        return codigo_saida_;
    }

    int status = 0;
    while (waitpid(pid_, &status, 0) < 0) {
        if (errno != EINTR) {
            pid_ = -1;
            return codigo_saida_;
        }
    }
    pid_ = -1;

    if (WIFEXITED(status)) {
        codigo_saida_ = WEXITSTATUS(status);
    } else if (WIFSIGNALED(status)) {
        codigo_saida_ = 128 + WTERMSIG(status);
    }
    return codigo_saida_;
}

void ExternalProcessHandle::encerrar() {
    if (pid_ <= 0) {
        return;
    }

    kill(pid_, SIGTERM);
    for (int tentativa = 0; tentativa < 40; ++tentativa) {
        int status = 0;
        if (waitpid(pid_, &status, WNOHANG) == pid_) {
            pid_ = -1;
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    kill(pid_, SIGKILL);
    esperar();
}

} // namespace retroforge::process
