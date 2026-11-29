#include "logica/posicoes.h"
#include "config.h"
#include <Preferences.h>
#include <stdint.h>

struct Limites {
  long aberta;
  long fechada;
};

static Preferences prefs;
static_assert(PASSOS_DEMO_POR_METRO > 0 && 3 * PASSOS_DEMO_POR_METRO <= CURSO_MAX_PASSOS,
              "O curso de demonstracao deve estar dentro do limite configurado.");

static Limites limites = {PASSOS_DEMO_POR_METRO, 0};
static bool nvsDisponivel = false;

static bool cursoValido(const Limites& par) {
  const int64_t curso = static_cast<int64_t>(par.aberta) - par.fechada;
  return curso > 0 && curso <= CURSO_MAX_PASSOS;
}

void inicializarPosicoes() {
  nvsDisponivel = prefs.begin(NVS_NAMESPACE, false);
  if (!nvsDisponivel) return;

  if (prefs.isKey("limites")) {
    Limites salvos = {};
    if (prefs.getBytes("limites", &salvos, sizeof(salvos)) == sizeof(salvos)
        && cursoValido(salvos)) {
      limites = salvos;
    }
  } else if (prefs.isKey("aberta") && prefs.isKey("fechada")) {
    const Limites antigos = {prefs.getLong("aberta", 0), prefs.getLong("fechada", 0)};
    if (cursoValido(antigos)) limites = antigos;
  }
}

bool posicoesValidas() { return cursoValido(limites); }
long posicoesAberta() { return limites.aberta; }
long posicoesFechada() { return limites.fechada; }

bool posicoesSalvar(long aberta, long fechada) {
  const Limites novos = {aberta, fechada};
  if (!nvsDisponivel || !cursoValido(novos)) return false;
  if (prefs.putBytes("limites", &novos, sizeof(novos)) != sizeof(novos)) return false;
  limites = novos;
  return true;
}

bool posicoesSelecionarTamanho(int metros) {
  const int64_t aberta = limites.fechada + PASSOS_DEMO_POR_METRO * static_cast<int64_t>(metros);
  if (metros < 1 || metros > 3 || aberta > INT32_MAX) return false;
  limites.aberta = static_cast<long>(aberta);
  return true;
}
