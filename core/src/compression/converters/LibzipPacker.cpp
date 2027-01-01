#include "retroforge/compression/converters/LibzipPacker.hpp"

#include <filesystem>
#include <memory>

#include <zip.h>

namespace retroforge::compression::converters {

namespace fs = std::filesystem;

namespace {

struct DescartadorDeZip {
    void operator()(zip_t *arquivo) const { zip_discard(arquivo); }
};

void ao_progredir(zip_t *, double fracao, void *dados) {
    static_cast<models::ConversionJob *>(dados)->set_progresso(static_cast<int>(fracao * 100));
}

int deve_cancelar(zip_t *, void *dados) {
    return static_cast<models::ConversionJob *>(dados)->is_cancelado() ? 1 : 0;
}

} // namespace

bool LibzipPacker::comprimir(const std::shared_ptr<models::ConversionJob> &job,
                             const fs::path &saida) {
    const fs::path origem(job->caminho_origem());
    int codigo_erro = 0;
    job->notificar("libzip: packing " + origem.string());

    std::unique_ptr<zip_t, DescartadorDeZip> arquivo(
        zip_open(saida.c_str(), ZIP_CREATE | ZIP_TRUNCATE, &codigo_erro));
    if (!arquivo) {
        job->set_mensagem_erro("could not create the .zip (libzip " + std::to_string(codigo_erro) +
                               ")");
        return false;
    }

    zip_source_t *fonte = zip_source_file(arquivo.get(), origem.c_str(), 0, -1);
    if (!fonte) {
        job->set_mensagem_erro("could not read the source file");
        return false;
    }

    if (zip_file_add(arquivo.get(), origem.filename().c_str(), fonte, ZIP_FL_ENC_UTF_8) < 0) {
        zip_source_free(fonte);
        job->set_mensagem_erro("could not add the file to the .zip");
        return false;
    }

    zip_register_progress_callback_with_state(arquivo.get(), 0.01, ao_progredir, nullptr,
                                              job.get());
    zip_register_cancel_callback_with_state(arquivo.get(), deve_cancelar, nullptr, job.get());

    if (zip_close(arquivo.get()) < 0) {
        job->set_mensagem_erro(std::string("could not write the .zip: ") +
                               zip_strerror(arquivo.get()));
        return false;
    }
    arquivo.release();

    job->set_progresso(100);
    return true;
}

} // namespace retroforge::compression::converters
