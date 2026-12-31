#include "Teste.hpp"

#include "retroforge/bootstrap/CompressionEngineFactory.hpp"
#include "retroforge/compression/converters/ConversorExterno.hpp"
#include "retroforge/process/ExternalProcessHandle.hpp"

#include <chrono>
#include <memory>
#include <thread>

using namespace retroforge;
using compression::ResultadoRoteamento;
using models::Console;
namespace fs = std::filesystem;

namespace {

class ConversorDeShell : public compression::converters::ConversorExterno {
  public:
    explicit ConversorDeShell(std::string script) : script_(std::move(script)) {}
    std::string extensao_saida() const override { return ".out"; }
    std::string nome_ferramenta() const override { return "sh"; }
    bool disponivel() const override { return true; }

  protected:
    std::vector<std::string> montar_comando(const models::ConversionJob &job,
                                            const fs::path &saida) const override {
        return {"sh", "-c", script_, "sh", job.caminho_origem(), saida.string()};
    }

  private:
    std::string script_;
};

ResultadoRoteamento converter(const std::string &script,
                              const std::shared_ptr<models::ConversionJob> &job) {
    compression::CompressionRouter roteador;
    roteador.register_strategy(Console::PS1, std::make_shared<ConversorDeShell>(script));
    return roteador.rotear(job);
}

} // namespace

int main() {
    using compression::converters::extrair_porcentagem;
    VERIFICAR(extrair_porcentagem("Compressing, 45.3% complete") == 45);
    VERIFICAR(extrair_porcentagem("100%") == 100);
    VERIFICAR(!extrair_porcentagem("sem progresso"));

    DiretorioTemporario pasta;
    // Nome hostil: nenhum trecho pode ser interpretado por um shell.
    auto origem = pasta.escrever("jogo $(touch INVADIDO) \"aspas\".bin", "dados");
    auto destino = origem;
    destino.replace_extension(".out");
    auto novo_job = [&] {
        return std::make_shared<models::ConversionJob>(origem.string(), Console::PS1);
    };

    VERIFICAR(converter("echo erro grave >&2; echo lixo > \"$2\"; exit 3", novo_job()) ==
              ResultadoRoteamento::Falhou);
    VERIFICAR(!fs::exists(destino));
    VERIFICAR(std::distance(fs::directory_iterator(pasta.caminho), fs::directory_iterator{}) == 1);

    VERIFICAR(converter("cp \"$1\" \"$2\"", novo_job()) == ResultadoRoteamento::Convertido);
    VERIFICAR(fs::exists(destino));
    VERIFICAR(!fs::exists(pasta.caminho / "INVADIDO"));
    VERIFICAR(converter("cp \"$1\" \"$2\"", novo_job()) == ResultadoRoteamento::DestinoExistente);

    auto job_sobrescrever = novo_job();
    job_sobrescrever->set_sobrescrever(true);
    VERIFICAR(converter("cp \"$1\" \"$2\"", job_sobrescrever) == ResultadoRoteamento::Convertido);

    fs::remove(destino);
    auto job = novo_job();
    std::thread cancelador([job] {
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        job->cancelar();
    });
    auto inicio = std::chrono::steady_clock::now();
    VERIFICAR(converter("echo x > \"$2\"; exec sleep 30", job) == ResultadoRoteamento::Cancelado);
    VERIFICAR(std::chrono::steady_clock::now() - inicio < std::chrono::seconds(10));
    cancelador.join();
    VERIFICAR(!fs::exists(destino));

    auto roteador = bootstrap::CompressionEngineFactory::criar();
    auto cdi = std::make_shared<models::ConversionJob>("x.cdi", Console::DreamcastModificado);
    VERIFICAR(roteador.rotear(cdi) == ResultadoRoteamento::BloqueadoPorSeguranca);

    auto rom = pasta.escrever("cartucho.sfc", std::string(4096, 'a'));
    auto job_zip = std::make_shared<models::ConversionJob>(rom.string(), Console::SNES);
    VERIFICAR(roteador.rotear(job_zip) == ResultadoRoteamento::Convertido);
    VERIFICAR(fs::exists(pasta.caminho / "cartucho.zip"));

    return falhas == 0 ? 0 : 1;
}
