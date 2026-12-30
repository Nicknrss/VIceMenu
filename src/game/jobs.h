// O que espera quadros do jogo (criar um carro, uma pessoa) roda numa segunda fibra: na do menu, ele piscaria.
// As duas fibras são do mesmo script do ViceHook e se revezam; nunca correm ao mesmo tempo.
#pragma once
#include <functional>
#include <utility>

namespace vicemenu {

class Jobs {
public:
    // Um por vez. false quando ainda há um em curso: segurar o botão não enche o mundo de carros.
    bool start(std::function<void()> job) {
        if (busy_) return false;
        next_ = std::move(job);
        busy_ = true;
        return true;
    }
    bool waiting() const { return static_cast<bool>(next_); }
    void run() {
        const auto job = std::exchange(next_, nullptr);
        if (job) job();
    }
    void done() { busy_ = false; }  // também depois de um erro

private:
    std::function<void()> next_;
    bool busy_ = false;
};

}  // namespace vicemenu
