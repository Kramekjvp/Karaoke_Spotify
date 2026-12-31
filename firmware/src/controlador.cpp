#include "controlador.hpp"

#include <algorithm>

namespace {

constexpr int64_t TOCANDO_MS = 3000;
constexpr int64_t PARADO_MS = 10000;
constexpr int64_t PAUSA_CURTA_MS = 60000;  // até aqui, uma pausa é vigiada de perto
constexpr int64_t FOLGA_FIM_MS = 300;      // consulta logo após o fim previsto
constexpr int64_t MINIMO_MS = 500;
constexpr int MAX_TENTATIVAS_CAPA = 3;

// 1 -> base, 2 -> 2x, 3 -> 4x..., até o teto.
int64_t recuo(int falhas, int64_t base, int64_t teto) {
    return std::min(teto, base << std::min(std::max(falhas - 1, 0), 10));
}

}  // namespace

void Controlador::mudarPara(Fase fase, const std::string& detalhe) {
    _e.fase = fase;
    _e.detalhe = detalhe;
    if (!_e.comMusica()) {
        _e.faixa = {};
        _e.letra.reset();
        _e.capa.reset();
    }
    _d.publicar(_e);
}

void Controlador::mostrarLogin(const std::string& endereco, const std::string& aviso) {
    _e.endereco = endereco;
    mudarPara(Fase::Login, aviso);
}

bool Controlador::musicaEmAndamento() const {
    if (!_e.comMusica()) return false;
    return !_e.faixa.tocando || _e.posicaoMs(_d.agoraMs()) < _e.faixa.duracaoMs;
}

void Controlador::semWifi(const std::string& motivo) {
    if (!musicaEmAndamento()) mudarPara(Fase::SemWifi, motivo);
}

int64_t Controlador::proximaConsulta(int64_t agora) const {
    if (_paradoDesdeMs >= 0) {
        return agora - _paradoDesdeMs < PAUSA_CURTA_MS ? TOCANDO_MS : PARADO_MS;
    }
    const int64_t restante = _e.faixa.duracaoMs - _e.posicaoMs(agora) + FOLGA_FIM_MS;
    return std::max(MINIMO_MS, std::min(TOCANDO_MS, restante));
}

int64_t Controlador::passo() {
    const Consulta c = _d.consultar(_d.agoraMs());
    if (c.tipo != Consulta::Ok && c.tipo != Consulta::NadaTocando) return receberErro(c);
    _falhasSpotify = 0;
    const int64_t agora = _d.agoraMs();
    const bool tocando = c.tipo == Consulta::Ok && c.faixa.tocando;
    if (tocando) {
        _paradoDesdeMs = -1;
    } else if (_paradoDesdeMs < 0) {
        _paradoDesdeMs = agora;
    }
    if (c.tipo == Consulta::Ok) return receberFaixa(c.faixa);
    mudarPara(Fase::Parado);
    return proximaConsulta(agora);
}

int64_t Controlador::receberFaixa(const Faixa& faixa) {
    const bool nova = !_e.comMusica() || _e.faixa.id != faixa.id;
    if (_e.faixa.capaUrl != faixa.capaUrl) _e.capa.reset();  // outro álbum
    _e.faixa = faixa;
    _e.lidoEmMs = _d.agoraMs();
    if (nova) {
        _e.letra.reset();
        _falhasLetra = 0;
        _novaBuscaMs = 0;
        _tentativasCapa = 0;
        mudarPara(Fase::Buscando);
    } else {
        _d.publicar(_e);
    }

    const bool faltaLetra = _e.fase == Fase::Buscando || _e.fase == Fase::ErroLetra;
    if (!faltaLetra || _d.agoraMs() < _novaBuscaMs) {
        // A letra tem prioridade; a capa vem depois.
        if (_e.capa || faixa.capaUrl.empty() || _tentativasCapa >= MAX_TENTATIVAS_CAPA) {
            return proximaConsulta(_d.agoraMs());
        }
        ++_tentativasCapa;
        _e.capa = _d.buscarCapa(faixa.capaUrl);
        if (!_e.capa) return proximaConsulta(_d.agoraMs());
        _d.publicar(_e);
        return 0;
    }

    ResultadoBusca r = _d.buscarLetra(
        {faixa.titulo, faixa.artista, static_cast<int>((faixa.duracaoMs + 500) / 1000)});
    switch (r.tipo) {
        case ResultadoBusca::Achou:
            _e.letra = std::make_shared<const Letra>(std::move(r.letra));
            mudarPara(Fase::ComLetra);
            break;
        case ResultadoBusca::Instrumental: mudarPara(Fase::Instrumental); break;
        case ResultadoBusca::NaoAchou: mudarPara(Fase::SemLetra); break;
        case ResultadoBusca::Falha:
            _novaBuscaMs = _d.agoraMs() + recuo(++_falhasLetra, 10000, 300000);
            mudarPara(Fase::ErroLetra, "Vou tentar de novo");
            break;
    }
    return 0;  // a busca pode ter demorado: confere já se a música ainda é a mesma
}

int64_t Controlador::receberErro(const Consulta& c) {
    if (c.tipo == Consulta::PrecisaLogin) {
        mudarPara(Fase::Login, c.detalhe);
        return 60000;
    }
    // Falha passageira: a música em andamento segue pelo relógio local.
    const bool limite = c.tipo == Consulta::Limite;
    if (!musicaEmAndamento()) {
        mudarPara(Fase::ErroSpotify, limite ? "Limite de consultas; aguardando" : c.detalhe);
    }
    if (limite) return std::max(1, c.esperaS) * 1000LL;
    return recuo(++_falhasSpotify, 5000, 60000);
}
