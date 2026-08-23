#include "retroforge/batch/BatchConversionManager.hpp"

namespace retroforge::batch {

BatchConversionManager::BatchConversionManager(
    compression::CompressionRouter &roteador, size_t numero_de_threads,
    std::shared_ptr<concurrency::ICpuMonitor> monitor_cpu, double limiar_throttle_percentual)
    : roteador_(roteador), pool_(numero_de_threads) {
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

    pool_.enfileirar([this, job] { roteador_.rotear(job); });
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
void BatchConversionManager::aguardar_conclusao() { pool_.aguardar_ociosidade(); }

} // namespace retroforge::batch
