#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>

// Peças do servidor local que não dependem da rede.

struct PedidoWeb {
    bool post = false;
    std::string caminho = {};
    std::string corpo = {};
};

struct RespostaWeb {
    int status = 200;
    std::string corpo = {};
    std::string destino = {};  // endereço, quando o status é 302
};

using Atender = std::function<RespostaWeb(const PedidoWeb&)>;

// Lê "a=1&b=dois+tr%C3%AAs".
std::map<std::string, std::string> lerFormulario(const std::string& corpo);

std::string escaparHtml(const std::string& texto);

// Página completa, no visual do aparelho.
std::string montarPagina(const std::string& miolo);

// Resposta DNS que aponta qualquer nome para `ip`. É o que faz o celular abrir
// o portal sozinho. Vazia se o pedido não for uma consulta válida.
std::string responderDns(const std::string& pedido, const uint8_t ip[4]);
