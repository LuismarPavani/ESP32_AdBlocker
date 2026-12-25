// Estatisticas em RAM para a tela inicial (zeram ao reiniciar)
#include "appGlobals.h"

#define SLOTS 144      // 24 h em blocos de 10 min
#define TOPS 32

struct Slot { uint32_t id, ok, bl; };
struct Top { char nome[64]; uint32_t n; };
struct Cli { uint32_t ip, n, bl; };
static Slot hist[SLOTS];
static Top tops[TOPS];
static Cli clis[16];
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

static uint32_t slotAtual() { return esp_timer_get_time() / 600000000ULL + 1; }

void statsNote(const char* dominio, bool blocked, uint32_t ip) {
  char nome[64];
  size_t i = 0;
  for (; dominio[i] && i < sizeof(nome) - 1; i++) {
    char c = dominio[i];
    nome[i] = (isalnum((unsigned char)c) || c == '.' || c == '-' || c == '_') ? c : '?';
  }
  nome[i] = 0;
  uint32_t id = slotAtual();
  portENTER_CRITICAL(&mux);
  Slot& s = hist[id % SLOTS];
  if (s.id != id) s = {id, 0, 0};
  blocked ? s.bl++ : s.ok++;
  int c = 0; // aparelho: o mesmo IP, senao substitui o menos ativo
  for (int k = 0; k < 16; k++) {
    if (clis[k].ip == ip) { c = k; break; }
    if (clis[k].n < clis[c].n) c = k;
  }
  if (clis[c].ip != ip) clis[c] = {ip, 0, 0};
  clis[c].n++;
  if (blocked) {
    clis[c].bl++;
    int m = 0; // ranking aproximado: nome novo herda a contagem do menor
    for (int k = 0; k < TOPS; k++) {
      if (!strcmp(tops[k].nome, nome)) { m = k; break; }
      if (tops[k].n < tops[m].n) m = k;
    }
    if (strcmp(tops[m].nome, nome)) strcpy(tops[m].nome, nome);
    tops[m].n++;
  }
  portEXIT_CRITICAL(&mux);
}

String statsJson() {
  static Slot h[SLOTS]; static Top t[TOPS]; static Cli c[16]; // copia para montar fora da trava
  portENTER_CRITICAL(&mux);
  memcpy(h, hist, sizeof(h)); memcpy(t, tops, sizeof(t)); memcpy(c, clis, sizeof(c));
  portEXIT_CRITICAL(&mux);
  uint32_t agora = slotAtual();
  String j = "{\"hist\":[";
  j.reserve(6000);
  for (uint32_t id = agora > SLOTS ? agora - SLOTS + 1 : 1; id <= agora; id++) {
    Slot& s = h[id % SLOTS];
    if (j[j.length() - 1] != '[') j += ',';
    j += "[" + String(s.id == id ? s.ok : 0) + "," + String(s.id == id ? s.bl : 0) + "]";
  }
  j += "],\"top\":[";
  for (int k = 0; k < TOPS; k++) {
    if (!t[k].n) continue;
    if (j[j.length() - 1] != '[') j += ',';
    j += "[\"" + String(t[k].nome) + "\"," + String(t[k].n) + "]";
  }
  j += "],\"cli\":[";
  for (int k = 0; k < 16; k++) {
    if (!c[k].n) continue;
    if (j[j.length() - 1] != '[') j += ',';
    j += "[\"" + IPAddress(c[k].ip).toString() + "\"," + String(c[k].n) + "," + String(c[k].bl) + "]";
  }
  return j + "]}";
}
