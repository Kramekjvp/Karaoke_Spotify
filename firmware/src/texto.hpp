#pragma once
#include <functional>
#include <string>
#include <vector>

// Quebra de linha em UTF-8, sem depender da tela (testável no PC).

// Devolve a largura do texto em pixels.
using Medidor = std::function<int(const std::string&)>;

// Divide o texto em linhas de até `largura` pixels, de preferência nos espaços.
// Palavras maiores que a linha são cortadas, sem partir caracteres acentuados.
std::vector<std::string> quebrarLinhas(const std::string& texto, int largura,
                                       const Medidor& medir);

// Limita a `maximo` linhas; se sobrar texto, a última termina em "…".
void limitarLinhas(std::vector<std::string>& linhas, size_t maximo, int largura,
                   const Medidor& medir);
