#include "web.hpp"

namespace {

int hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::string decodificar(const std::string& s) {
    std::string saida;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '%' && i + 2 < s.size() && hex(s[i + 1]) >= 0 && hex(s[i + 2]) >= 0) {
            saida += static_cast<char>(hex(s[i + 1]) * 16 + hex(s[i + 2]));
            i += 2;
        } else {
            saida += s[i] == '+' ? ' ' : s[i];
        }
    }
    return saida;
}

}  // namespace

std::map<std::string, std::string> lerFormulario(const std::string& corpo) {
    std::map<std::string, std::string> campos;
    for (size_t inicio = 0; inicio < corpo.size();) {
        size_t fim = corpo.find('&', inicio);
        if (fim == std::string::npos) fim = corpo.size();
        const std::string par = corpo.substr(inicio, fim - inicio);
        const size_t igual = par.find('=');
        if (igual != std::string::npos) {
            campos[decodificar(par.substr(0, igual))] = decodificar(par.substr(igual + 1));
        }
        inicio = fim + 1;
    }
    return campos;
}

std::string escaparHtml(const std::string& texto) {
    std::string saida;
    for (char c : texto) {
        switch (c) {
            case '&': saida += "&amp;"; break;
            case '<': saida += "&lt;"; break;
            case '>': saida += "&gt;"; break;
            case '"': saida += "&quot;"; break;
            case '\'': saida += "&#39;"; break;
            default: saida += c;
        }
    }
    return saida;
}

std::string montarPagina(const std::string& miolo) {
    return "<!DOCTYPE html><html lang=\"pt-BR\"><head><meta charset=\"utf-8\">"
           "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
           "<title>Letras</title><style>"
           "body{font:18px/1.5 system-ui,sans-serif;background:#121212;color:#eee;"
           "max-width:30em;margin:2em auto;padding:0 1.2em}"
           "label{display:block;margin-top:1em}"
           "input,select,button{font:inherit;width:100%;box-sizing:border-box;padding:.6em;"
           "margin-top:.3em;border-radius:8px;border:1px solid #555;background:#222;color:#eee}"
           "button{margin-top:1.5em;background:#1ed760;color:#000;border:0;font-weight:bold}"
           "small{color:#aaa}.aviso{color:#ffb74d}"
           "</style></head><body><h1>Letras</h1>" +
           miolo + "</body></html>";
}

std::string responderDns(const std::string& pedido, const uint8_t ip[4]) {
    constexpr size_t CABECALHO = 12;
    const auto byte = [&](size_t i) { return static_cast<uint8_t>(pedido[i]); };
    // Só consultas comuns (bit QR em 0, opcode 0) com exatamente uma pergunta.
    if (pedido.size() < CABECALHO || (byte(2) & 0xF8) != 0 || byte(4) != 0 || byte(5) != 1) {
        return "";
    }
    size_t fim = CABECALHO;
    while (fim < pedido.size() && byte(fim) != 0) {
        if (byte(fim) > 63) return "";
        fim += byte(fim) + 1u;
    }
    if (fim + 5 > pedido.size()) return "";  // zero final, tipo e classe
    const bool tipoA = byte(fim + 1) == 0 && byte(fim + 2) == 1;
    fim += 5;

    std::string r = pedido.substr(0, fim);
    r[2] = static_cast<char>(0x84 | (byte(2) & 0x01));  // resposta, com autoridade
    r[3] = 0;
    r[6] = 0;
    r[7] = tipoA ? 1 : 0;  // para os outros tipos (IPv6...), nenhuma resposta
    r[8] = r[9] = r[10] = r[11] = 0;
    if (tipoA) {
        const char resposta[] = {'\xC0', '\x0C', 0, 1, 0, 1, 0, 0, 0, 0, 0, 4};
        r.append(resposta, sizeof(resposta));
        r.append(reinterpret_cast<const char*>(ip), 4);
    }
    return r;
}
