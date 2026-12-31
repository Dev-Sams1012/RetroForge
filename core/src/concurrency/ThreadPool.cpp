#include "retroforge/concurrency/ThreadPool.hpp"

namespace retroforge::concurrency {
ThreadPool::ThreadPool(size_t numero_de_threads) {
    if (numero_de_threads == 0) {
        numero_de_threads = 1;
    }
    trabalhadores_.reserve(numero_de_threads);
    for (size_t i = 0; i < numero_de_threads; ++i) {
        trabalhadores_.emplace_back(&ThreadPool::loop_trabalhador, this);
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard<std::mutex> trava(mutex_fila_);
        parar_.store(true);
    }
    condicao_fila_.notify_all();
    for (auto &trabalhador : trabalhadores_) {
        if (trabalhador.joinable()) {
            trabalhador.join();
        }
    }
}

void ThreadPool::enfileirar(std::function<void()> tarefa) {
    {
        std::lock_guard<std::mutex> trava(mutex_fila_);
        fila_tarefas_.push(std::move(tarefa));
    }
    condicao_fila_.notify_one();
}

void ThreadPool::pausar() { pausado_.store(true); }

void ThreadPool::retomar() {
    {
        std::lock_guard<std::mutex> trava(mutex_fila_);
        pausado_.store(false);
    }
    condicao_fila_.notify_all();
}

void ThreadPool::loop_trabalhador() {
    while (true) {
        std::function<void()> tarefa;
        {
            std::unique_lock<std::mutex> trava(mutex_fila_);

            condicao_fila_.wait(trava, [this] {
                return parar_.load() || (!pausado_.load() && !fila_tarefas_.empty());
            });

            if (parar_.load() && fila_tarefas_.empty()) {
                return;
            }

            if (pausado_.load() && !parar_.load()) {
                continue;
            }

            tarefa = std::move(fila_tarefas_.front());
            fila_tarefas_.pop();

            ++tarefas_ativas_;
        }

        tarefa();

        {
            std::lock_guard<std::mutex> trava(mutex_fila_);
            --tarefas_ativas_;
            if (fila_tarefas_.empty() && tarefas_ativas_ == 0) {
                condicao_ociosidade_.notify_all();
            }
        }
    }
}

void ThreadPool::aguardar_ociosidade() {
    std::unique_lock<std::mutex> trava(mutex_fila_);

    condicao_ociosidade_.wait(trava,
                              [this] { return fila_tarefas_.empty() && tarefas_ativas_ == 0; });
}

} // namespace retroforge::concurrency
