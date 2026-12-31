#pragma once
#include <memory>
#include <string>

#include "capa.hpp"

// Abre o JPEG da capa. Vazio se o arquivo for inválido ou faltar memória.
std::shared_ptr<const Capa> abrirCapa(const std::string& jpeg);
