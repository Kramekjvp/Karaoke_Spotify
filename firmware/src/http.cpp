#include "http.hpp"

#include <cctype>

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
