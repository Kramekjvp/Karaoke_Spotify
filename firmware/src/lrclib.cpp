#include "lrclib.hpp"

#include <ArduinoJson.h>

#include <cctype>
#include <cmath>
#include <vector>

namespace {

constexpr const char* API = "https://lrclib.net/api";
constexpr int TOLERANCIA_S = 3;  // versões com outra duração não sincronizam

const char* const RUIDOS[] = {"remaster", "remastered", "remasterizado", "remasterizada",
                              "mono",     "stereo",     "live",          "ao vivo",
                              "version",  "versão",     "edit",          "deluxe",
                              "bonus",    "feat",       "ft"};

bool parteDePalavra(char c) {
    const auto u = static_cast<unsigned char>(c);
    return u >= 0x80 || std::isalnum(u);
}

bool temRuido(const std::string& trecho) {
    std::string s = trecho;
    for (char& c : s) {
        if (static_cast<unsigned char>(c) < 0x80) c = std::tolower(static_cast<unsigned char>(c));
    }
    for (const char* ruido : RUIDOS) {
        const std::string r = ruido;
        for (size_t i = s.find(r); i != std::string::npos; i = s.find(r, i + 1)) {
            const size_t fim = i + r.size();
            if ((i == 0 || !parteDePalavra(s[i - 1])) &&
                (fim == s.size() || !parteDePalavra(s[fim]))) {
                return true;
            }
        }
    }
    return false;
}

// O que uma resposta do LRCLIB ofereceu.
struct Candidato {
    bool instrumental = false;
    std::string sincronizada;
    std::string simples;
};

bool duracaoCompativel(JsonVariantConst item, int duracaoS) {
    return duracaoS <= 0 ||
           std::fabs(item["duration"].as<double>() - duracaoS) <= TOLERANCIA_S;
}

void avaliar(JsonVariantConst item, int duracaoS, double& melhorDiferenca, Candidato& c) {
    const char* simples = item["plainLyrics"];
    if (c.simples.empty() && simples) c.simples = simples;
    if (!duracaoCompativel(item, duracaoS)) return;
    if (item["instrumental"].as<bool>()) c.instrumental = true;
    const char* sincronizada = item["syncedLyrics"];
    if (!sincronizada || !*sincronizada) return;
    const double diferenca = std::fabs(item["duration"].as<double>() - duracaoS);
    if (!c.sincronizada.empty() && diferenca >= melhorDiferenca) return;
    melhorDiferenca = diferenca;
    c.sincronizada = sincronizada;
}

// Falso se o JSON for inválido ou não couber na memória.
bool interpretar(const std::string& corpo, int duracaoS, Candidato& c) {
    // Guarda só os campos usados: a busca traz até 20 músicas e passa de 100 KB.
    JsonDocument filtro;
    JsonObject campos = corpo[0] == '[' ? filtro.add<JsonObject>() : filtro.to<JsonObject>();
    for (const char* k : {"duration", "instrumental", "plainLyrics", "syncedLyrics"}) {
        campos[k] = true;
    }
    JsonDocument doc;
    if (deserializeJson(doc, corpo, DeserializationOption::Filter(filtro))) return false;
    double melhor = 0;
    if (doc.is<JsonArrayConst>()) {
        for (JsonVariantConst item : doc.as<JsonArrayConst>()) avaliar(item, duracaoS, melhor, c);
    } else {
        avaliar(doc.as<JsonVariantConst>(), duracaoS, melhor, c);
    }
    return true;
}

}  // namespace

std::string limparTitulo(const std::string& titulo) {
    std::string s = titulo;
    for (size_t i = 0; i < s.size();) {
        const char fecha = s[i] == '(' ? ')' : s[i] == '[' ? ']' : 0;
        const size_t fim = fecha ? s.find(fecha, i) : std::string::npos;
        if (fim != std::string::npos && temRuido(s.substr(i, fim - i))) {
            s.erase(i, fim - i + 1);
        } else {
            ++i;
        }
    }
    for (size_t i = s.find(" - "); i != std::string::npos; i = s.find(" - ", i + 1)) {
        if (temRuido(s.substr(i))) {
            // Corta no último " - " que ainda contém o ruído, para preservar o resto.
            const size_t seguinte = s.find(" - ", i + 1);
            if (seguinte != std::string::npos && temRuido(s.substr(seguinte))) continue;
            s.erase(i);
            break;
        }
    }
    std::string limpo;
    for (char c : s) {
        if (c == ' ' && (limpo.empty() || limpo.back() == ' ')) continue;
        limpo += c;
    }
    while (!limpo.empty() && limpo.back() == ' ') limpo.pop_back();
    return limpo.empty() ? titulo : limpo;
}

std::string codificarUrl(const std::string& texto) {
    static const char HEX_DIGITOS[] = "0123456789ABCDEF";
    std::string saida;
    for (unsigned char c : texto) {
        if (c < 0x80 && (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')) {
            saida += static_cast<char>(c);
        } else {
            saida += '%';
            saida += HEX_DIGITOS[c >> 4];
            saida += HEX_DIGITOS[c & 15];
        }
    }
    return saida;
}

ResultadoBusca buscarLetra(const Musica& musica, const HttpGet& get) {
    std::vector<std::string> titulos{musica.titulo};
    const std::string limpo = limparTitulo(musica.titulo);
    if (limpo != musica.titulo) titulos.push_back(limpo);

    bool falhou = false;
    std::string simples;
    for (const char* rota : {"/get", "/search"}) {
        const bool exata = std::string(rota) == "/get";
        for (const std::string& titulo : titulos) {
            std::string url = std::string(API) + rota + "?artist_name=" +
                              codificarUrl(musica.artista) + "&track_name=" + codificarUrl(titulo);
            if (exata && musica.duracaoS > 0) {
                url += "&duration=" + std::to_string(musica.duracaoS);
            }
            const RespostaHttp r = get(url);
            if (r.status == 404) continue;
            Candidato c;
            if (r.status != 200 || r.corpo.empty() || !interpretar(r.corpo, musica.duracaoS, c)) {
                falhou = true;
                continue;
            }
            if (!c.sincronizada.empty()) {
                Letra letra = lerLrc(c.sincronizada);
                if (!letra.versos.empty()) return {ResultadoBusca::Achou, std::move(letra)};
            }
            if (c.instrumental && c.simples.empty()) return {ResultadoBusca::Instrumental, {}};
            if (simples.empty()) simples = c.simples;
        }
    }
    if (!simples.empty()) {
        Letra letra = lerTextoSimples(simples, musica.duracaoS * 1000LL);
        if (!letra.versos.empty()) return {ResultadoBusca::Achou, std::move(letra)};
    }
    return {falhou ? ResultadoBusca::Falha : ResultadoBusca::NaoAchou, {}};
}
