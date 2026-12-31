#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "http.hpp"

namespace rede {

// Prepara o Wi-Fi, ainda desligado. Exige cofre::iniciar() antes.
bool iniciar();

// Liga o Wi-Fi e começa a conectar, sem esperar.
bool conectar(const std::string& nome, const std::string& senha);

bool conectado();

// Pede uma nova tentativa de conexão. Chame de tempos em tempos enquanto
// `conectado()` for falso.
void reconectar();

// Endereço na rede, ou vazio.
std::string ip();

// Redes ao alcance, da mais forte para a mais fraca. Leva alguns segundos.
std::vector<std::string> procurar();

// Cria a rede do próprio aparelho, para a configuração, no endereço 192.168.4.1.
constexpr uint8_t IP_PONTO[4] = {192, 168, 4, 1};
bool abrirPonto(const std::string& nome, const std::string& senha);
int aparelhosNoPonto();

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
