// Estatisticas da tela inicial: grafico salvo na flash, rankings so em RAM
#include "appGlobals.h"
#include <Preferences.h>
#include <esp_system.h>

#define SLOTS 144      // 24 h em blocos de 10 min
#define TOPS 32

struct Slot { uint32_t id, ok, bl; };
struct Top { char nome[64]; uint32_t n; };
struct Cli { uint32_t ip, n, bl; };
static Slot hist[SLOTS];
static Top tops[TOPS];
static Cli clis[16];
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

#define HIST_PATH DATA_DIR "/stats.bin"

// bloco de 10 min pelo relogio; 0 enquanto o NTP nao acertou a hora
static uint32_t slotAtual() {
  time_t t = time(nullptr);
  return t > 1700000000 ? t / 600 : 0;
}

static uint32_t rein[5]; // total, energia, brownout, falha, software
static bool sujo = false;

static void statsSave() {
  if (!sujo) return;
  static Slot copia[SLOTS];
  portENTER_CRITICAL(&mux);
  memcpy(copia, hist, sizeof(copia));
  sujo = false;
  portEXIT_CRITICAL(&mux);
  File f = STORAGE.open(HIST_PATH ".tmp", FILE_WRITE);
  if (!f) return;
  bool ok = f.write((uint8_t*)copia, sizeof(copia)) == sizeof(copia);
  f.close();
  if (ok) {
    STORAGE.remove(HIST_PATH);
    STORAGE.rename(HIST_PATH ".tmp", HIST_PATH);
  }
}

static void statsTask(void*) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(3600000)); // 1 h
    statsSave();
  }
}

// chamar no boot, antes do servidor DNS
void statsInit() {
  static bool feito = false;
  if (feito) return;
  feito = true;
  File f = STORAGE.open(HIST_PATH, FILE_READ);
  if (f) {
    if (f.size() == sizeof(hist)) f.read((uint8_t*)hist, sizeof(hist));
    f.close();
  }
  int tipo = 0;
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: tipo = 1; break;
    case ESP_RST_BROWNOUT: tipo = 2; break;
    case ESP_RST_PANIC:
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: tipo = 3; break;
    case ESP_RST_SW: tipo = 4; break;
    default: break;
  }
  Preferences p;
  if (p.begin("stats", false)) {
    if (p.getBytesLength("rein") == sizeof(rein)) p.getBytes("rein", rein, sizeof(rein));
    rein[0]++;
    if (tipo) rein[tipo]++;
    p.putBytes("rein", rein, sizeof(rein));
    p.end();
  }
  esp_register_shutdown_handler(statsSave); // salva antes de um reinicio controlado
  xTaskCreate(statsTask, "statsTask", 4096, NULL, 1, NULL);
}

String statsReinicios() {
  String j = "[";
  for (int i = 0; i < 5; i++) j += (i ? "," : "") + String(rein[i]);
  return j + "]";
}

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
  if (id) {
    Slot& s = hist[id % SLOTS];
    if (s.id != id) s = {id, 0, 0};
    blocked ? s.bl++ : s.ok++;
    sujo = true;
  }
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
  for (uint32_t id = agora ? agora - SLOTS + 1 : 1; id <= agora; id++) {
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
