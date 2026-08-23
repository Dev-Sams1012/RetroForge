#include "retroforge/concurrency/monitors/LinuxProcStatCpuMonitor.hpp"

#include <fstream>
#include <string>

namespace retroforge::concurrency::monitors {

LinuxProcStatCpuMonitor::Amostra LinuxProcStatCpuMonitor::ler_amostra_atual() const {
    std::ifstream arquivo("/proc/stat");
    std::string rotulo;

    uint64_t usuario = 0, gentil = 0, sistema = 0, ocioso = 0;
    uint64_t iowait = 0, irq = 0, softirq = 0, roubado = 0;
    arquivo >> rotulo >> usuario >> gentil >> sistema >> ocioso >> iowait >> irq >> softirq >>
        roubado;

    Amostra amostra;
    amostra.ocioso = ocioso + iowait;
    amostra.total = usuario + gentil + sistema + ocioso + iowait + irq + softirq + roubado;

    return amostra;
}

double LinuxProcStatCpuMonitor::uso_percentual() {
    Amostra atual = ler_amostra_atual();

    if (!tem_amostra_anterior_) {
        amostra_anterior_ = atual;
        tem_amostra_anterior_ = true;
        return 0.0;
    }

    uint64_t delta_total = atual.total - amostra_anterior_.total;
    uint64_t delta_ocioso = atual.ocioso - amostra_anterior_.ocioso;
    amostra_anterior_ = atual;
    if (delta_total == 0) {
        return 0.0;
    }

    double fracao_ociosa = static_cast<double>(delta_ocioso) / static_cast<double>(delta_total);
    return (1.0 - fracao_ociosa) * 100.0;
}

} // namespace retroforge::concurrency::monitors
