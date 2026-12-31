#pragma once
#include <string>

#include "ajustes.hpp"

// Guarda os ajustes e o refresh token na memória interna (NVS), que resiste a
// queda de energia. Ainda sem criptografia: quem tiver a placa em mãos consegue
// ler a flash, inclusive a senha do Wi-Fi.
namespace cofre {

// Prepara a NVS. Chame antes das outras e de ligar o Wi-Fi.
bool iniciar();

Ajustes lerAjustes();
// Trocar o Client ID apaga o token, que só vale para o app antigo.
bool guardarAjustes(const Ajustes& a);

std::string lerToken();
void guardarToken(const std::string& token);

// Pedido para abrir o portal depois de reiniciar.
struct PedidoPortal {
    bool existe = false;
    std::string aviso = {};  // preenchido quando foi por falha de conexão
};
void pedirPortal(const std::string& aviso);
PedidoPortal retirarPedidoPortal();

}  // namespace cofre
