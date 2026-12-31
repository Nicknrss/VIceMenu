#include <winsock2.h>
#include <ws2tcpip.h>

#include "remote/server.h"

#include <bcrypt.h>

#include <cstdio>
#include <cstdlib>
#include <utility>

#include "remote/page.inc"

namespace vicemenu {

namespace {

// Só endereços de rede de casa e do próprio PC.
bool isHome(uint32_t ip) {
    const uint32_t a = ip >> 24, b = (ip >> 16) & 255;
    return a == 127 || a == 10 || (a == 172 && b >= 16 && b < 32) || (a == 192 && b == 168) || (a == 169 && b == 254);
}

// O endereço que este PC usa na rede. Ligar um socket UDP não manda nada: só escolhe a rota.
uint32_t myAddress() {
    const SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return 0;
    sockaddr_in to{};
    to.sin_family = AF_INET;
    to.sin_port = htons(9);
    to.sin_addr.s_addr = htonl(0xC0000201);  // 192.0.2.1, reservado para exemplos
    sockaddr_in mine{};
    int size = sizeof(mine);
    const bool good = connect(s, reinterpret_cast<sockaddr*>(&to), sizeof(to)) == 0 && getsockname(s, reinterpret_cast<sockaddr*>(&mine), &size) == 0;
    closesocket(s);
    return good ? ntohl(mine.sin_addr.s_addr) : 0;
}

std::string reply(const char* status, const char* type, const std::string& body) {
    return std::string("HTTP/1.1 ") + status + "\r\nContent-Type: " + type + "\r\nContent-Length: " + std::to_string(body.size()) +
           "\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nReferrer-Policy: no-referrer\r\nConnection: close\r\n\r\n" + body;
}

}  // namespace

std::string jsonText(const std::string& text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') out += '\\';
        if (static_cast<unsigned char>(c) < 0x20) out += ' ';
        else out += c;
    }
    return out + "\"";
}

bool Remote::start(bool homeNetwork) {
    if (running_) return true;
    stop();
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data)) return false;
    const uint32_t ip = homeNetwork ? myAddress() : 0x7F000001;
    uint8_t random[6];
    const SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_addr.s_addr = htonl(ip);  // só na rede de casa, e não em todas as placas
    int size = sizeof(at);
    if (!ip || !isHome(ip) || BCryptGenRandom(nullptr, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG) || s == INVALID_SOCKET ||
        bind(s, reinterpret_cast<sockaddr*>(&at), sizeof(at)) || listen(s, 8) || getsockname(s, reinterpret_cast<sockaddr*>(&at), &size)) {
        if (s != INVALID_SOCKET) closesocket(s);
        WSACleanup();
        return false;
    }
    key_.clear();
    char text[64];
    for (const uint8_t byte : random) {
        snprintf(text, sizeof(text), "%02x", byte);
        key_ += text;
    }
    snprintf(text, sizeof(text), "http://%u.%u.%u.%u:%u/", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255, ntohs(at.sin_port));
    address_ = text + key_;
    socket_ = s;
    running_ = true;
    thread_ = std::thread([this] { serve(); });
    return true;
}

void Remote::stop() {
    if (!thread_.joinable()) return;
    running_ = false;
    closesocket(static_cast<SOCKET>(socket_));  // solta o accept
    if (WaitForSingleObject(thread_.native_handle(), 500) == WAIT_OBJECT_0) {
        thread_.join();
        WSACleanup();
    } else {
        // Não deve acontecer. A thread usa este módulo: ele fica na memória até o jogo fechar.
        HMODULE self;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<const wchar_t*>(&isHome), &self);
        thread_.detach();
    }
    address_.clear();
}

void Remote::serve() {
    while (running_) {
        sockaddr_in from{};
        int size = sizeof(from);
        const SOCKET client = accept(static_cast<SOCKET>(socket_), reinterpret_cast<sockaddr*>(&from), &size);
        if (client == INVALID_SOCKET) {
            if (running_) Sleep(50);
            continue;
        }
        if (running_ && isHome(ntohl(from.sin_addr.s_addr))) {
            u_long quick = 1;
            ioctlsocket(client, FIONBIO, &quick);
            const ULONGLONG until = GetTickCount64() + 1500;  // um aparelho mudo não prende os outros
            // Espera em pedaços curtos, para o desligamento não esperar também.
            const auto ready = [&](bool writing) {
                while (running_ && GetTickCount64() < until) {
                    fd_set set;
                    FD_ZERO(&set);
                    FD_SET(client, &set);
                    timeval slice{0, 20000};
                    const int got = select(0, writing ? nullptr : &set, writing ? &set : nullptr, nullptr, &slice);
                    if (got) return got > 0;
                }
                return false;
            };
            std::string request;
            char part[1024];
            while (request.size() < 4096 && request.find("\r\n\r\n") == std::string::npos && ready(false)) {
                const int got = recv(client, part, sizeof(part), 0);
                if (got <= 0) break;
                request.append(part, static_cast<size_t>(got));
            }
            bool drop = request.find("\r\n\r\n") == std::string::npos;
            const std::string out = drop ? std::string() : answer(request, drop);
            for (size_t sent = 0; !drop && sent < out.size() && ready(true);) {
                const int now = send(client, out.data() + sent, static_cast<int>(out.size() - sent), 0);
                if (now <= 0) break;
                sent += static_cast<size_t>(now);
            }
            shutdown(client, SD_SEND);
        }
        closesocket(client);
    }
}

std::string Remote::answer(const std::string& request, bool& drop) {
    const size_t space = request.find(' '), end = request.find(' ', space + 1);
    if (space == std::string::npos || end == std::string::npos) return drop = true, std::string();
    const std::string method = request.substr(0, space), path = request.substr(space + 1, end - space - 1);
    // Sem a chave certa, a resposta é sempre a mesma.
    const std::string start = "/" + key_;
    unsigned wrong = path.size() < start.size();
    for (size_t i = 0; i < start.size(); i++) wrong |= static_cast<unsigned>((i < path.size() ? path[i] : 0) ^ start[i]);
    const std::string rest = path.size() >= start.size() ? path.substr(start.size()) : std::string();
    if (wrong || (!rest.empty() && rest[0] != '/')) return reply("404 Not Found", "text/plain", "404");
    if (method == "GET" && rest.empty()) return reply("200 OK", "text/html; charset=utf-8", kRemotePage);
    if (method == "GET" && rest == "/state") {
        const std::lock_guard hold(lock_);
        return reply("200 OK", "application/json; charset=utf-8", state_);
    }
    if (method == "POST" && rest.rfind("/do/", 0) == 0) {  // /do/<comando>/<página>/<item>
        char what[12] = {};
        unsigned page = 0;
        int item = 0;
        if (sscanf(rest.c_str(), "/do/%11[a-z]/%u/%d", what, &page, &item) == 3) {
            const std::lock_guard hold(lock_);
            if (commands_.size() < 16) commands_.push_back({what, item, page});
            return reply("200 OK", "application/json", "{}");
        }
    }
    return reply("400 Bad Request", "text/plain", "400");
}

void Remote::show(std::string json) {
    const std::lock_guard hold(lock_);
    state_ = std::move(json);
}

std::vector<RemoteCommand> Remote::take() {
    const std::lock_guard hold(lock_);
    return std::exchange(commands_, {});
}

}  // namespace vicemenu
