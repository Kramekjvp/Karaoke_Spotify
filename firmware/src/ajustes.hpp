#pragma once
#include <string>

// O que o usuário preenche no portal de configuração.
struct Ajustes {
    std::string rede;
    std::string senha;
    std::string clientId;  // do app criado no Spotify Developer Dashboard
};
