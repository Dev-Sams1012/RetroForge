#pragma once

namespace retroforge::concurrency {

class ICpuMonitor {

  public:
    virtual ~ICpuMonitor() = default;

    virtual double uso_percentual() = 0;
};

} // namespace retroforge::concurrency