// O controle pelo celular: uma página na rede de casa que mostra a página aberta do menu e manda comandos a ele.
// Desligado até o jogador ligar, e só até o jogo fechar. O endereço leva uma chave nova a cada vez, e só entra quem está
// na mesma rede. Não depende do ViceHook.
#pragma once
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace vicemenu {

struct RemoteCommand { std::string what; int item = 0; unsigned page = 0; };

class Remote {
public:
    ~Remote() { stop(); }
    bool start(bool homeNetwork = true);  // false: só neste PC, para os testes
    void stop();  // na hora, mesmo com um aparelho no meio de um pedido
    bool running() const { return running_; }
    const std::string& address() const { return address_; }
    void show(std::string json);  // o estado que o celular pede
    std::vector<RemoteCommand> take();

private:
    void serve();
    std::string answer(const std::string& request, bool& drop);

    std::atomic<bool> running_ = false;
    uintptr_t socket_ = 0;
    std::thread thread_;
    std::mutex lock_;
    std::string address_, key_, state_ = "{}";
    std::vector<RemoteCommand> commands_;
};

std::string jsonText(const std::string& text);  // com as aspas

}  // namespace vicemenu
