#pragma once

#include <cstddef>
#include <functional>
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
    // Chamado pela thread trabalhadora quando um job termina.
    using AoConcluir = std::function<void(const std::shared_ptr<models::ConversionJob> &,
                                          compression::ResultadoRoteamento)>;

    BatchConversionManager(compression::CompressionRouter &roteador, size_t numero_de_threads,
                           std::shared_ptr<concurrency::ICpuMonitor> monitor_cpu = nullptr,
                           double limiar_throttle_percentual = 95.0, AoConcluir ao_concluir = {});

    void adicionar_job(std::shared_ptr<models::ConversionJob> job);
    bool cancelar_job(const std::string &caminho_origem);
    void cancelar_todos();

    void aguardar_conclusao();

  private:
    compression::CompressionRouter &roteador_;
    AoConcluir ao_concluir_;
    std::mutex mutex_jobs_;
    std::unordered_map<std::string, std::shared_ptr<models::ConversionJob>> jobs_por_caminho_;
    // Declarados por ultimo: o throttle para antes do pool, e o pool drena a
    // fila antes que o estado usado pelas tarefas seja destruido.
    concurrency::ThreadPool pool_;
    std::unique_ptr<concurrency::AutoThrottleController> throttle_;
};

} // namespace retroforge::batch
