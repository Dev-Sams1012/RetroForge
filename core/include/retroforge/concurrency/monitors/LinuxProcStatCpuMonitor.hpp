#pragma once

#include <cstdint>

#include "retroforge/concurrency/ICpuMonitor.hpp"

namespace retroforge::concurrency::monitors {

class LinuxProcStatCpuMonitor : public ICpuMonitor {

  public:
    double uso_percentual() override;

  private:
    struct Amostra {
        uint64_t ocioso = 0;
        uint64_t total = 0;
    };

    Amostra ler_amostra_atual() const;
    Amostra amostra_anterior_{};
    bool tem_amostra_anterior_ = false;
};

} // namespace retroforge::concurrency::monitors