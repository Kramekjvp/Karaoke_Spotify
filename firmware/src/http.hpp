#pragma once
#include <functional>
#include <string>

struct PedidoHttp {
    std::string url;
    std::string autorizacao = {};  // cabeçalho Authorization; vazio = não envia
    std::string formulario = {};   // se preenchido, o pedido vira um POST
};

struct RespostaHttp {
    int status = 0;  // 0 = falha de rede
    std::string corpo = {};
    int esperaS = 0;  // cabeçalho Retry-After, se veio
};

// Recebida de fora pela lógica, para tudo poder ser testado no PC.
using Http = std::function<RespostaHttp(const PedidoHttp&)>;

std::string codificarUrl(const std::string& texto);
