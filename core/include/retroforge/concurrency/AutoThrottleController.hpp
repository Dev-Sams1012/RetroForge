#pragma once

#include "retroforge/concurrency/ICpuMonitor.hpp"
#include "retroforge/concurrency/ThreadPool.hpp"

#include <atomic>
#include <memory>
#include <thread>

namespace retroforge::concurrency {

class AutoThrottleController {
  public:
    AutoThrottleController(ThreadPool &pool, std::shared_ptr<ICpuMonitor> monitor,
                           double limiar_percentual = 95.0);

    ~AutoThrottleController();

    void iniciar();
    void parar();

  private:
    void loop_monitoramento();

    ThreadPool &pool_;
    std::shared_ptr<ICpuMonitor> monitor_;
    double limiar_percentual_;
    std::thread thread_monitoramento_;
    std::atomic<bool> executando_{false};
};

} // namespace retroforge::concurrency
