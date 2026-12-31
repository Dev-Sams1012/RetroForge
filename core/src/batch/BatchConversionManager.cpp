#include "retroforge/batch/BatchConversionManager.hpp"

#include <exception>

namespace retroforge::batch {

BatchConversionManager::BatchConversionManager(
    compression::CompressionRouter &roteador, size_t numero_de_threads,
    std::shared_ptr<concurrency::ICpuMonitor> monitor_cpu, double limiar_throttle_percentual,
    AoConcluir ao_concluir)
    : roteador_(roteador), ao_concluir_(std::move(ao_concluir)), pool_(numero_de_threads) {
    if (monitor_cpu) {
        throttle_ = std::make_unique<concurrency::AutoThrottleController>(
            pool_, std::move(monitor_cpu), limiar_throttle_percentual);
        throttle_->iniciar();
    }
}

void BatchConversionManager::adicionar_job(std::shared_ptr<models::ConversionJob> job) {
    {
        std::lock_guard<std::mutex> trava(mutex_jobs_);
        jobs_por_caminho_[job->caminho_origem()] = job;
    }

    pool_.enfileirar([this, job] {
        auto resultado = compression::ResultadoRoteamento::Falhou;
        try {
            resultado = roteador_.rotear(job);
        } catch (const std::exception &erro) {
            job->set_mensagem_erro(erro.what());
        }
        if (ao_concluir_) {
            ao_concluir_(job, resultado);
        }
    });
}

bool BatchConversionManager::cancelar_job(const std::string &caminho_origem) {
    std::lock_guard<std::mutex> trava(mutex_jobs_);
    auto encontrado = jobs_por_caminho_.find(caminho_origem);
    if (encontrado == jobs_por_caminho_.end()) {
        return false;
    }
    encontrado->second->cancelar();
    return true;
}

void BatchConversionManager::cancelar_todos() {
    // Sem o throttle a fila nao fica pausada, e os jobs cancelados saem logo.
    if (throttle_) {
        throttle_->parar();
    }
    std::lock_guard<std::mutex> trava(mutex_jobs_);
    for (auto &[caminho, job] : jobs_por_caminho_) {
        job->cancelar();
    }
}

void BatchConversionManager::aguardar_conclusao() { pool_.aguardar_ociosidade(); }

} // namespace retroforge::batch
