#include "retroforge/compression/CompressionRouter.hpp"

#include <system_error>

namespace retroforge::compression {

using models::Console;
namespace fs = std::filesystem;

bool bloqueado_por_seguranca(Console console) {
    return console == Console::DreamcastModificado || console == Console::PSP_PBP;
}

void CompressionRouter::register_strategy(Console console,
                                          std::shared_ptr<ICompressionStrategy> estrategia) {
    estrategias_[console] = std::move(estrategia);
}

const ICompressionStrategy *CompressionRouter::estrategia_para(Console console) const {
    if (bloqueado_por_seguranca(console)) {
        return nullptr;
    }
    auto encontrado = estrategias_.find(console);
    return encontrado == estrategias_.end() ? nullptr : encontrado->second.get();
}

ResultadoRoteamento CompressionRouter::rotear(const std::shared_ptr<models::ConversionJob> &job) {
    if (bloqueado_por_seguranca(job->console_alvo())) {
        return ResultadoRoteamento::BloqueadoPorSeguranca;
    }

    auto encontrado = estrategias_.find(job->console_alvo());
    if (encontrado == estrategias_.end()) {
        return ResultadoRoteamento::ConsoleNaoSuportado;
    }
    if (job->is_cancelado()) {
        return ResultadoRoteamento::Cancelado;
    }

    auto &estrategia = *encontrado->second;

    fs::path destino(job->caminho_destino());
    if (destino.empty()) {
        destino = job->caminho_origem();
        destino.replace_extension(estrategia.extensao_saida());
    }

    std::error_code erro;
    if (fs::exists(destino, erro) &&
        (!job->sobrescrever() || fs::equivalent(destino, job->caminho_origem(), erro))) {
        return ResultadoRoteamento::DestinoExistente;
    }
    if (!estrategia.disponivel()) {
        job->set_mensagem_erro("install " + estrategia.nome_ferramenta());
        return ResultadoRoteamento::FerramentaAusente;
    }

    fs::path parcial = destino;
    parcial.replace_extension(".parcial" + estrategia.extensao_saida());
    fs::remove(parcial, erro);

    bool sucesso = estrategia.comprimir(job, parcial);

    if (sucesso && !job->is_cancelado()) {
        fs::rename(parcial, destino, erro);
        if (!erro) {
            return ResultadoRoteamento::Convertido;
        }
        job->set_mensagem_erro("could not write " + destino.string() + ": " + erro.message());
    }

    std::error_code erro_limpeza;
    fs::remove(parcial, erro_limpeza);
    return job->is_cancelado() ? ResultadoRoteamento::Cancelado : ResultadoRoteamento::Falhou;
}

} // namespace retroforge::compression
