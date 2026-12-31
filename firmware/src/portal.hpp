#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <vector>

#include "ajustes.hpp"
#include "web.hpp"

// Páginas do portal de configuração do Wi-Fi.
class Portal {
public:
    Portal(Ajustes atuais, std::vector<std::string> redes, std::string aviso,
           std::function<bool(const Ajustes&)> guardar);

    RespostaWeb atender(const PedidoWeb& p);

    // Verdadeiro depois que os ajustes foram gravados.
    bool concluido() const { return _concluido; }

private:
    RespostaWeb formulario(const std::string& aviso, const Ajustes& preenchido) const;
    RespostaWeb salvar(const std::string& corpo);

    Ajustes _atuais;
    std::vector<std::string> _redes;
    std::string _aviso;
    std::function<bool(const Ajustes&)> _guardar;
    std::atomic<bool> _concluido{false};
};
