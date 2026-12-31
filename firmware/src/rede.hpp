#pragma once
#include <string>

#include "lrclib.hpp"

namespace rede {

// Liga o Wi-Fi e começa a conectar, sem esperar.
bool iniciar(const char* nome, const char* senha);

bool conectado();

// Pede uma nova tentativa de conexão. Chame de tempos em tempos enquanto
// `conectado()` for falso.
void reconectar();

// Motivo da última desconexão, pronto para mostrar na tela.
std::string motivo();

// GET por HTTPS, com verificação do certificado.
RespostaHttp get(const std::string& url);

}  // namespace rede
