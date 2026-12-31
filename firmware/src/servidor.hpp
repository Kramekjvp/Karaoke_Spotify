#pragma once
#include "web.hpp"

// Servidor HTTP na porta 80. `atender` roda na tarefa do servidor.
class Servidor {
public:
    explicit Servidor(Atender atender) : _atender(std::move(atender)) {}
    ~Servidor();
    Servidor(const Servidor&) = delete;
    Servidor& operator=(const Servidor&) = delete;

    bool iniciar();

private:
    Atender _atender;
    void* _httpd = nullptr;
};

// Liga o DNS que leva qualquer endereço ao portal. Fica ligado até reiniciar.
bool iniciarDns(const uint8_t ip[4]);
