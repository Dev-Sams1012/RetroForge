#include "retroforge/concurrency/AutoThrottleController.hpp"

#include <chrono>

namespace retroforge::concurrency {
using namespace std::chrono_literals;

AutoThrottleController::AutoThrottleController(ThreadPool &pool,
                                               std::shared_ptr<ICpuMonitor> monitor,
                                               double limiar_percentual)
    : pool_(pool), monitor_(std::move(monitor)), limiar_percentual_(limiar_percentual) {}

AutoThrottleController::~AutoThrottleController() { parar(); }

void AutoThrottleController::iniciar() {
    executando_.store(true);
    thread_monitoramento_ = std::thread(&AutoThrottleController::loop_monitoramento, this);
}

void AutoThrottleController::parar() {
    executando_.store(false);

    if (thread_monitoramento_.joinable()) {
        thread_monitoramento_.join();
    }
}

void AutoThrottleController::loop_monitoramento() {
    bool pausado_pelo_throttle = false;

    while (executando_.load()) {
        double uso = monitor_->uso_percentual();

        if (uso >= limiar_percentual_ && !pausado_pelo_throttle) {
            pool_.pausar();
            pausado_pelo_throttle = true;
        } else if (uso < limiar_percentual_ && pausado_pelo_throttle) {
            pool_.retomar();
            pausado_pelo_throttle = false;
        }

        std::this_thread::sleep_for(500ms);
    }

    if (pausado_pelo_throttle) {
        pool_.retomar();
    }
}

} // namespace retroforge::concurrency