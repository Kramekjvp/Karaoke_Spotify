#pragma once
#include "lrclib.hpp"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copie src/secrets.exemplo.h para src/secrets.h e preencha o Wi-Fi."
#endif

// Música fixa da etapa 2. Na etapa 3, ela passa a vir do Spotify.
inline const Musica MUSICA{"Tempo Perdido", "Legião Urbana", 302};
