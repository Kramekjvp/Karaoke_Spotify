#pragma once

// Página que recebe o retorno do Spotify e o repassa ao aparelho (docs/index.html).
// Precisa estar cadastrada, idêntica, nas Redirect URIs do app no Spotify.
constexpr const char* PAGINA_LOGIN = "https://kramekjvp.github.io/Karaoke_Spotify/";

// Ajuste fino da sincronia, em ms: positivo adianta a letra, negativo atrasa.
constexpr int AJUSTE_MS = 0;
