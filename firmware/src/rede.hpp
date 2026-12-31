#pragma once
#include <string>

#include "http.hpp"

namespace rede {

// Liga o Wi-Fi e começa a conectar, sem esperar.
bool iniciar(const char* nome, const char* senha);

bool conectado();

// Pede uma nova tentativa de conexão. Chame de tempos em tempos enquanto
// `conectado()` for falso.
void reconectar();

// Motivo da última desconexão, pronto para mostrar na tela.
std::string motivo();

struct Recebido {
    std::string corpo;
    int esperaS = 0;
    bool grandeDemais = false;
};

// Conexão HTTPS, com verificação do certificado. Mantém a ligação aberta entre
// pedidos ao mesmo servidor, o que evita refazer a negociação a cada consulta.
class Conexao {
public:
    Conexao() = default;
    ~Conexao();
    Conexao(const Conexao&) = delete;
    Conexao& operator=(const Conexao&) = delete;

    RespostaHttp pedir(const PedidoHttp& pedido);
    void fechar();

private:
    RespostaHttp tentar(const PedidoHttp& pedido);

    void* _cliente = nullptr;
    Recebido _recebido;
};

}  // namespace rede
