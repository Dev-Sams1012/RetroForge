#pragma once

#include <cstddef>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "retroforge/compression/CompressionRouter.hpp"
#include "retroforge/concurrency/AutoThrottleController.hpp"
#include "retroforge/concurrency/ICpuMonitor.hpp"
#include "retroforge/concurrency/ThreadPool.hpp"
#include "retroforge/models/ConversionJob.hpp"

namespace retroforge::batch {

class BatchConversionManager {
  public:
    BatchConversionManager(compression::CompressionRouter &roteador, size_t numero_de_threads,
                           std::shared_ptr<concurrency::ICpuMonitor> monitor_cpu = nullptr,
                           double limiar_throttle_percentual = 95.0);

    void adicionar_job(std::shared_ptr<models::ConversionJob> job);
    bool cancelar_job(const std::string &caminho_origem);

    void aguardar_conclusao();

  private:
    compression::CompressionRouter &roteador_;
    concurrency::ThreadPool pool_;
    std::unique_ptr<concurrency::AutoThrottleController> throttle_;
    std::mutex mutex_jobs_;
    std::unordered_map<std::string, std::shared_ptr<models::ConversionJob>> jobs_por_caminho_;
};

} // namespace retroforge::batch