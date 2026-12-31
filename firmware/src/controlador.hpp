#pragma once
#include <functional>

#include "estado.hpp"
#include "lrclib.hpp"

// Conduz os estados: consulta o Spotify, busca a letra quando a música muda e
// decide quando consultar de novo. Não conhece rede, relógio nem tela.
class Controlador {
public:
    struct Dependencias {
        std::function<Consulta(int64_t agoraMs)> consultar;
        std::function<ResultadoBusca(const Musica&)> buscarLetra;
        std::function<int64_t()> agoraMs;
        std::function<void(const Estado&)> publicar;  // chamada a cada mudança
        // Baixa a capa do álbum; vazio se falhar.
        std::function<std::shared_ptr<const Capa>(const std::string& url)> buscarCapa;
    };
    explicit Controlador(Dependencias d) : _d(std::move(d)) {}

    // Uma rodada. Devolve quantos ms esperar até a próxima.
    int64_t passo();

    bool precisaLogin() const { return _e.fase == Fase::Login; }
    // Mostra o QR code de login, que leva ao endereço do aparelho.
    void mostrarLogin(const std::string& endereco, const std::string& aviso);

    // Avisa que o Wi-Fi caiu. Uma música em andamento continua na tela.
    void semWifi(const std::string& motivo);

private:
    int64_t receberFaixa(const Faixa& faixa);
    int64_t receberErro(const Consulta& c);
    int64_t proximaConsulta(int64_t agora) const;
    bool musicaEmAndamento() const;
    void mudarPara(Fase fase, const std::string& detalhe = "");

    Dependencias _d;
    Estado _e;
    int64_t _paradoDesdeMs = -1;  // -1 = tocando
    int _falhasSpotify = 0;
    int _falhasLetra = 0;
    int _tentativasCapa = 0;
    int64_t _novaBuscaMs = 0;
};
