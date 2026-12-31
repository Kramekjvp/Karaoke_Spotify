#pragma once
#include <vector>

#include "../src/quadro.hpp"

// Telas de exemplo do simulador. Textos próprios (não são letras de música), para
// exercitar acentos, quebra de linha, troca de fonte e todos os estilos.
inline std::vector<Quadro> montarDemo(std::shared_ptr<const Capa> capa) {
    const auto verso = [](const char* anterior, const char* atual, const char* proxima, uint32_t cor) {
        Quadro q;
        q.titulo = "Luzes da Cidade";
        q.artista = "Banda Exemplo";
        q.anterior = anterior;
        q.atual = atual;
        q.proxima = proxima;
        q.cor = cor;
        q.posicaoS = 84;
        q.duracaoS = 200;
        return q;
    };
    std::vector<Quadro> d;
    d.push_back(verso("E eu sigo pela calçada", "Contando as luzes do caminho até a sua janela",
                      "Amanhã a gente recomeça", capa ? capa->cor : 0x27527A));
    d.push_back(verso("", "Olá, coração!", "àáâã ç éê í óôõ úü ÀÁÂÃ Ç ÉÊ Í ÓÔÕ ÚÜ", 0x1F5C4A));
    d.push_back(verso("Este verso anterior é comprido demais e termina cortado", "",
                      "“Aspas”, reticências… e travessão —", 0x4B3B8F));
    d.push_back(verso("Verso curto",
                      "Quando o verso é realmente muito longo, a tela troca para uma fonte menor "
                      "e ainda assim mantém tudo bem legível",
                      "Fim", 0x7A4A1A));
    d.back().titulo = "Um título bem comprido para testar o corte no rodapé da tela";
    d.back().posicaoS = 754;
    d.back().duracaoS = 755;
    d.push_back(verso("Linha anterior", "Pausada nesta linha", "Próxima linha", 0x8A3B5C));
    d.back().pausado = true;

    Quadro q = verso("", "", "Letra sem sincronia", 0x1D5475);
    q.estilo = Quadro::Texto;
    q.linhas = {"Primeira linha de exemplo", "Segunda linha de exemplo", "", "Quarta, com acentuação",
                "Quinta linha, que é comprida demais e termina cortada", "Sexta linha", "Sétima linha"};
    d.push_back(q);
    q = verso("", "Buscando letra...", "", COR_PADRAO);
    q.estilo = Quadro::Aviso;
    d.push_back(q);

    q = Quadro{};
    q.estilo = Quadro::Capa;
    q.titulo = "Luzes da Cidade";
    q.artista = "Banda Exemplo";
    q.atual = "Letra não encontrada";
    q.capa = capa;
    if (capa) q.cor = capa->cor;
    d.push_back(q);
    q.titulo = "Um título muito comprido que precisa ser cortado em algum ponto";
    q.artista = "Banda Exemplo, Convidada Especial, Orquestra";
    q.atual = "Falha ao buscar a letra";
    q.proxima = "Vou tentar de novo";
    q.pausado = true;
    q.capa = nullptr;
    q.cor = COR_PADRAO;
    d.push_back(q);

    q = Quadro{};
    q.estilo = Quadro::Aviso;
    q.atual = "Conectando ao Wi-Fi...";
    q.proxima = "Rede não encontrada (só 2,4 GHz)";
    d.push_back(q);
    q = Quadro{};
    q.estilo = Quadro::Qr;
    q.titulo = "Configurar o aparelho";
    q.proxima = "Rede não encontrada (só 2,4 GHz)";
    q.linhas = {"1. Leia o código para entrar na rede Letras-w7km", "Senha: wmkwmkwmkw",
                "2. Acesse 192.168.4.1"};
    q.qr = "WIFI:T:WPA;S:Letras-w7km;P:wmkwmkwmkw;;";
    d.push_back(q);
    q.titulo = "Entre no Spotify";
    q.proxima = "O acesso não foi autorizado";
    q.linhas = {"1. Use o mesmo Wi-Fi no celular", "2. Leia o código e autorize",
                "Ou acesse 192.168.100.100"};
    q.qr = "http://192.168.100.100/";
    d.push_back(q);
    return d;
}
