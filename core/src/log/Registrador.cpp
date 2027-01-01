#include "retroforge/log/Registrador.hpp"

#include <ctime>
#include <iomanip>
#include <stdexcept>

namespace retroforge::log {

Registrador::Registrador(const std::filesystem::path &caminho) : arquivo_(caminho, std::ios::app) {
    if (!arquivo_) {
        throw std::runtime_error("nao foi possivel abrir o log " + caminho.string());
    }
}

void Registrador::registrar(const std::string &mensagem) {
    std::lock_guard<std::mutex> trava(mutex_);
    const std::time_t agora = std::time(nullptr);
    std::tm local{};
    localtime_r(&agora, &local);
    arquivo_ << std::put_time(&local, "%F %T") << "  " << mensagem << std::endl;
}

} // namespace retroforge::log
