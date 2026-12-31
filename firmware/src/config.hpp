#pragma once

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copie src/secrets.exemplo.h para src/secrets.h e preencha."
#endif

#if !defined(SPOTIFY_CLIENT_ID) || !defined(SPOTIFY_REFRESH_TOKEN)
#error "Faltam os dados do Spotify em src/secrets.h. Veja src/secrets.exemplo.h."
#endif

// Ajuste fino da sincronia, em ms: positivo adianta a letra, negativo atrasa.
constexpr int AJUSTE_MS = 0;
