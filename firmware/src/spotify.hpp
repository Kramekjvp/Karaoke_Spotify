#pragma once
#include <cstdint>
#include <functional>
#include <string>

#include "http.hpp"

// O que está tocando, segundo o Spotify.
struct Faixa {
    std::string id;  // identifica a faixa; arquivos locais usam nome e artista
    std::string titulo;
    std::string artista;   // o principal, usado na busca da letra
    std::string artistas;  // todos, para mostrar na tela
    std::string album;
    std::string capaUrl;  // JPEG de cerca de 300 px; vazio se não houver
    int64_t duracaoMs = 0;
    int64_t progressoMs = 0;
    bool tocando = false;
};

struct Consulta {
    enum Tipo {
        Ok,
        NadaTocando,
        PrecisaLogin,  // refresh token ausente, vencido ou revogado
        Limite,        // erro 429: aguardar `esperaS`
        Falha          // rede ou erro do servidor
    } tipo = Falha;
    Faixa faixa = {};
    int esperaS = 0;
    std::string detalhe = {};
};

class Spotify {
public:
    // `guardar` é chamada quando o Spotify troca o refresh token.
    Spotify(Http http, std::string clientId, std::string refreshToken,
            std::function<void(const std::string&)> guardar);

    // Conclui o login: troca o código autorizado pelos tokens.
    Consulta entrar(const std::string& codigo, const std::string& verificador,
                    const std::string& redirectUri, int64_t agoraMs);

    // Pergunta o que está tocando, renovando o access token se preciso.
    Consulta consultar(int64_t agoraMs);

private:
    // Devolve Ok se há um access token válido.
    Consulta renovar(int64_t agoraMs);

    bool guardarTokens(const RespostaHttp& r, int64_t agoraMs);

    Http _http;
    std::string _clientId;
    std::string _refreshToken;
    std::function<void(const std::string&)> _guardar;
    std::string _accessToken;
    int64_t _venceMs = 0;
};
