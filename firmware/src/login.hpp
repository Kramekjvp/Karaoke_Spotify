#pragma once
#include <array>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>

#include "web.hpp"

// Login no Spotify pelo celular (Authorization Code com PKCE).
//   1. O QR code leva a http://<ip>/, que encaminha ao Spotify.
//   2. O Spotify devolve o código à página HTTPS, que o repassa a /callback.
//   3. /callback entrega o código em /codigo, no corpo do pedido.
// O verificador nunca sai do aparelho; sem ele, o código não serve a ninguém.
class Login {
public:
    using Sha256 = std::array<uint8_t, 32>;
    struct Dependencias {
        std::function<void(uint8_t*, size_t)> sortear;
        std::function<Sha256(const std::string&)> sha256;
    };
    struct Retorno {
        std::string codigo;  // vazio = o usuário não autorizou
        std::string verificador;
    };

    Login(std::string clientId, std::string pagina, Dependencias d);

    // Endereço do aparelho na rede. Se mudar, o login em andamento é descartado.
    void definirIp(const std::string& ip);

    // Chamado pela tarefa do servidor.
    RespostaWeb atender(const PedidoWeb& p);

    // Verdadeiro uma vez por retorno recebido. Chamado pela tarefa de rede.
    bool retirar(Retorno& r);

private:
    RespostaWeb iniciar();
    RespostaWeb receber(const std::string& corpo);
    std::string sortearTexto(size_t bytes) const;

    const std::string _clientId;
    const std::string _pagina;
    const Dependencias _d;

    std::mutex _trava;
    std::string _ip;
    std::string _state;  // vazio = nenhum login em andamento
    std::string _verificador;
    bool _temRetorno = false;
    Retorno _retorno;
};
