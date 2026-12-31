#pragma once
#include <string>

// Guarda o refresh token na memória interna (NVS), que resiste a queda de energia.
// Ainda sem criptografia: quem tiver a placa em mãos consegue ler a flash.
namespace cofre {

// Devolve o token em uso. `inicial` é o do secrets.h: vale na primeira vez e
// sempre que for trocado por outro.
std::string lerToken(const std::string& inicial);

void guardarToken(const std::string& token);

}  // namespace cofre
