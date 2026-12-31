#pragma once

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace retroforge::concurrency {

class ThreadPool {
  public:
    explicit ThreadPool(size_t numero_de_threads);
    ~ThreadPool();

    void enfileirar(std::function<void()> tarefa);

    void pausar();
    void retomar();
    void aguardar_ociosidade();

  private:
    void loop_trabalhador();

    std::vector<std::thread> trabalhadores_;
    std::queue<std::function<void()>> fila_tarefas_;

    std::mutex mutex_fila_;
    std::condition_variable condicao_fila_;
    std::condition_variable condicao_ociosidade_;

    std::atomic<bool> parar_{false};
    std::atomic<bool> pausado_{false};
    size_t tarefas_ativas_{0};
};

} // namespace retroforge::concurrency