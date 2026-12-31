#include "spotify.hpp"

#include <ArduinoJson.h>

#include <algorithm>
#include <cstdlib>

namespace {

constexpr const char* URL_TOKEN = "https://accounts.spotify.com/api/token";
constexpr const char* URL_TOCANDO = "https://api.spotify.com/v1/me/player/currently-playing";
constexpr int ESPERA_PADRAO_S = 30;  // 429 sem Retry-After
constexpr int LARGURA_CAPA = 300;

std::string texto(JsonVariantConst v) {
    const char* s = v;
    return s ? s : "";
}

Consulta limite(const RespostaHttp& r) {
    Consulta c;
    c.tipo = Consulta::Limite;
    c.esperaS = r.esperaS > 0 ? r.esperaS : ESPERA_PADRAO_S;
    return c;
}

Consulta falha(const std::string& detalhe) {
    Consulta c;
    c.detalhe = detalhe;
    return c;
}

Consulta falhaHttp(int status) {
    return falha(status == 0 ? "Sem resposta da internet" : "Erro " + std::to_string(status));
}

Consulta interpretar(const std::string& corpo) {
    // A resposta completa traz listas longas (países, links); guarda só o usado.
    JsonDocument filtro;
    filtro["progress_ms"] = true;
    filtro["is_playing"] = true;
    JsonObject item = filtro["item"].to<JsonObject>();
    for (const char* k : {"id", "name", "duration_ms"}) item[k] = true;
    item["artists"][0]["name"] = true;
    item["album"]["name"] = true;
    item["album"]["images"][0]["url"] = true;
    item["album"]["images"][0]["width"] = true;

    JsonDocument doc;
    if (deserializeJson(doc, corpo, DeserializationOption::Filter(filtro))) {
        return falha("Resposta inválida");
    }
    Consulta c;
    JsonObjectConst musica = doc["item"];
    if (musica.isNull()) {  // anúncio ou podcast
        c.tipo = Consulta::NadaTocando;
        return c;
    }
    c.tipo = Consulta::Ok;
    Faixa& f = c.faixa;
    f.titulo = texto(musica["name"]);
    for (JsonVariantConst a : musica["artists"].as<JsonArrayConst>()) {
        const std::string nome = texto(a["name"]);
        if (f.artista.empty()) f.artista = nome;
        if (!f.artistas.empty()) f.artistas += ", ";
        f.artistas += nome;
    }
    f.id = texto(musica["id"]);
    if (f.id.empty()) f.id = f.titulo + "|" + f.artistas;
    f.album = texto(musica["album"]["name"]);
    int melhor = 0;
    for (JsonVariantConst img : musica["album"]["images"].as<JsonArrayConst>()) {
        const int diferenca = std::abs(img["width"].as<int>() - LARGURA_CAPA);
        if (!f.capaUrl.empty() && diferenca >= melhor) continue;
        melhor = diferenca;
        f.capaUrl = texto(img["url"]);
    }
    f.duracaoMs = musica["duration_ms"].as<int64_t>();
    f.progressoMs = doc["progress_ms"].as<int64_t>();
    f.tocando = doc["is_playing"].as<bool>();
    return c;
}

}  // namespace

Spotify::Spotify(Http http, std::string clientId, std::string refreshToken,
                 std::function<void(const std::string&)> guardar)
    : _http(std::move(http)),
      _clientId(std::move(clientId)),
      _refreshToken(std::move(refreshToken)),
      _guardar(std::move(guardar)) {}

Consulta Spotify::renovar(int64_t agoraMs) {
    Consulta c;
    if (_clientId.empty() || _refreshToken.empty()) {
        c.tipo = Consulta::PrecisaLogin;
        return c;
    }
    if (!_accessToken.empty() && agoraMs < _venceMs) {
        c.tipo = Consulta::Ok;
        return c;
    }
    const RespostaHttp r = _http({URL_TOKEN, "",
                                  "grant_type=refresh_token&refresh_token=" +
                                      codificarUrl(_refreshToken) +
                                      "&client_id=" + codificarUrl(_clientId)});
    if (r.status == 429) return limite(r);
    if (r.status == 400 || r.status == 401) {
        // invalid_grant = token vencido ou revogado. Insistir não adianta.
        JsonDocument doc;
        deserializeJson(doc, r.corpo);
        c.tipo = Consulta::PrecisaLogin;
        c.detalhe = texto(doc["error"]) == "invalid_client" ? "Client ID inválido" : "";
        _refreshToken.clear();
        return c;
    }
    if (r.status != 200) return falhaHttp(r.status);
    if (!guardarTokens(r, agoraMs)) return falha("Resposta inválida");
    c.tipo = Consulta::Ok;
    return c;
}

bool Spotify::guardarTokens(const RespostaHttp& r, int64_t agoraMs) {
    JsonDocument doc;
    if (deserializeJson(doc, r.corpo)) return false;
    const std::string access = texto(doc["access_token"]);
    if (access.empty()) return false;
    _accessToken = access;
    // Renova um minuto antes de vencer.
    _venceMs = agoraMs + std::max(60, (doc["expires_in"] | 3600) - 60) * 1000LL;
    const std::string novo = texto(doc["refresh_token"]);
    if (!novo.empty() && novo != _refreshToken) {
        _refreshToken = novo;
        if (_guardar) _guardar(novo);
    }
    return true;
}

Consulta Spotify::entrar(const std::string& codigo, const std::string& verificador,
                         const std::string& redirectUri, int64_t agoraMs) {
    const RespostaHttp r =
        _http({URL_TOKEN, "",
               "grant_type=authorization_code&code=" + codificarUrl(codigo) +
                   "&redirect_uri=" + codificarUrl(redirectUri) +
                   "&client_id=" + codificarUrl(_clientId) + "&code_verifier=" + verificador});
    if (r.status == 429) return limite(r);
    if (r.status != 200) return falhaHttp(r.status);
    if (!guardarTokens(r, agoraMs) || _refreshToken.empty()) return falha("Resposta inválida");
    Consulta c;
    c.tipo = Consulta::Ok;
    return c;
}

Consulta Spotify::consultar(int64_t agoraMs) {
    for (int tentativa = 0; tentativa < 2; ++tentativa) {
        const Consulta token = renovar(agoraMs);
        if (token.tipo != Consulta::Ok) return token;
        const RespostaHttp r = _http({URL_TOCANDO, "Bearer " + _accessToken});
        switch (r.status) {
            case 200: return interpretar(r.corpo);
            case 204: {
                Consulta c;
                c.tipo = Consulta::NadaTocando;
                return c;
            }
            case 401: _accessToken.clear(); continue;  // renova e tenta mais uma vez
            case 403: return falha("Acesso negado: confira o app no Spotify");
            case 429: return limite(r);
            default: return falhaHttp(r.status);
        }
    }
    return falhaHttp(401);
}
