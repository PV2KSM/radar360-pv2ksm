// Tela Wi-Fi: "explorador" das redes 2.4 GHz ao redor. Passivo (so escuta as transmissoes publicas).
// Pagina 1: lista das redes (nome, sinal, canal, cadeado). Pagina 2: congestionamento por canal, com
// sugestao do canal mais livre. Usa a varredura do modulo Net (netRequestScan), so enquanto a tela esta
// aberta. O ESP32-S3 so tem radio 2.4 GHz, entao redes 5 GHz nao aparecem.
#include "Wifi.h"
#include "Lang.h"
#include "Gfx.h"
#include "Net.h"
#include "Config.h"
#include "Feat.h"
#include <WiFi.h>
#include <esp_heap_caps.h>

static bool open_ = false;
static int page = 0;                 // 0 lista, 1 canais
static uint32_t scanAt = 0;
static int scroll = 0;

void wifiOpen() { open_ = true; page = 0; scroll = 0; scanAt = 0; }
void wifiClose() { open_ = false; }
bool wifiToggle() { page ^= 1; scroll = 0; return true; }   // toque curto alterna lista/canais

void wifiWork()
{
  if(!open_ || !feat.scrWifi) return;
  // pede uma varredura ao abrir e a cada ~8 s (a varredura suspende o Wi-Fi por um instante)
  if((!scanAt || (int32_t)(millis() - scanAt) >= 0) && !netScanRunning())
  {
    scanAt = millis() + 8000;
    netRequestScan();
  }
}

bool wifiAnimated() { return open_ && netScanRunning(); }

// barrinhas de sinal ▂▄▆█ conforme o dBm
static uint32_t rssiColor(int r) { return r >= -60 ? C_ACCENT : r >= -75 ? C_WARN : C_BAD; }
static int rssiBars(int r) { return r >= -55 ? 4 : r >= -67 ? 3 : r >= -78 ? 2 : 1; }

static void drawBars(int x, int y, int bars, uint32_t col)
{
  for(int i = 0; i < 4; i++)
  {
    const int h = 4 + i * 4;
    const uint32_t c = i < bars ? col : C_RING;
    canvas.fillRoundRect(x + i * 7, y - h / 2, 5, h, 1, c);
  }
}

static void drawList()
{
  gfxBackground();
  const ScanEntry *e; const int n = netScanResults(&e);
  const int hidden = netScanHidden();
  char head[48];
  if(n) snprintf(head, sizeof(head), T("Wi-Fi · %d networks%s","Wi-Fi · %d redes%s","Wi-Fi · %d redes%s"), n, hidden ? "" : "");
  else strlcpy(head, "Wi-Fi", sizeof(head));
  gfxText(head, CX, 40, FontBody, C_ACCENT);
  if(hidden) { char h[32]; snprintf(h, sizeof(h), T("+%d hidden","+%d ocultas","+%d ocultas"), hidden); gfxText(h, CX, 60, FxInter13, C_MUTED); }

  if(!n)
  {
    gfxText(netScanRunning() ? T("Scanning networks…","Procurando redes…","Buscando redes…") : T("No networks found","Nenhuma rede encontrada","Sin redes"), CX, 170, FontSmall, C_MUTED);
    gfxText(T("hold: channels","segure: ver canais","mantén: canales"), CX, 300, FxInter13, C_MUTED);
    return;
  }

  const int rows = min(n, 6);
  const int top = 92, rowH = 34;
  char myssid[33] = ""; if(netConnected()) strlcpy(myssid, WiFi.SSID().c_str(), sizeof(myssid));
  for(int i = 0; i < rows && i + scroll < n; i++)
  {
    const ScanEntry &w = e[i + scroll];
    const int y = top + i * rowH;
    const int hw = gfxRoundHalfWidth(y, 20);
    const int xl = CX - hw, xr = CX + hw;
    const bool mine = myssid[0] && !strcmp(w.ssid, myssid);
    if(mine) canvas.fillRoundRect(xl, y - rowH / 2 + 2, 2 * hw, rowH - 4, 8, 0x0E2420u);
    char nm[26]; strlcpy(nm, w.ssid, sizeof(nm));
    gfxTextFit(nm, xl + 14, y - 6, 2 * hw - 120, FontSmall, mine ? C_ACCENT : C_TEXT, middle_left);
    char sub[40]; snprintf(sub, sizeof(sub), T("channel %d%s","canal %d%s","canal %d%s"), w.channel, w.secure ? "" : T(" · open"," · aberta"," · abierta"));
    gfxText(sub, xl + 14, y + 10, FxInter13, w.secure ? C_MUTED : C_WARN, middle_left);
    drawBars(xr - 36, y - 4, rssiBars(w.rssi), rssiColor(w.rssi));
    char db[12]; snprintf(db, sizeof(db), "%d", w.rssi);
    gfxText(db, xr - 6, y + 10, FxInter13, C_MUTED, middle_right);
    if(!w.secure) {} // aberta ja sinalizada
  }
  // rodape
  char foot[40];
  if(n > 6) snprintf(foot, sizeof(foot), T("hold: channels","segure: ver canais","mantén: canales"));
  else snprintf(foot, sizeof(foot), T("hold: channels","segure: ver canais","mantén: canales"));
  gfxText(foot, CX, 324, FxInter13, C_MUTED);
}

static void drawChannels()
{
  gfxBackground();
  gfxText(T("2.4 GHz channels","Canais 2.4 GHz","Canales 2.4 GHz"), CX, 40, FontBody, C_ACCENT);
  uint8_t ap[14]; int8_t rssi[14];
  netChannelLoad(ap, rssi);
  int maxAp = 1;
  for(int c = 1; c <= 13; c++) if(ap[c] > maxAp) maxAp = ap[c];
  // peso de congestionamento: redes do canal + vizinhos (2.4 GHz se sobrepoe ~±2 canais)
  float load[14] = {0};
  float worst = 0.01f;
  for(int c = 1; c <= 13; c++)
  {
    for(int d = -2; d <= 2; d++) { const int k = c + d; if(k >= 1 && k <= 13) load[c] += ap[k] * (d == 0 ? 1.0f : d == 1 || d == -1 ? 0.6f : 0.3f); }
    if(load[c] > worst) worst = load[c];
  }
  const int myCh = netMyChannel();
  // melhor canal (menor carga), preferindo 1/6/11 em empate
  int best = 1; float bestL = 1e9f;
  for(int c : {1, 6, 11, 2, 3, 4, 5, 7, 8, 9, 10, 12, 13})
    if(load[c] < bestL - 0.01f) { bestL = load[c]; best = c; }

  const int gx0 = 44, gx1 = 316, gy1 = 250, gyTop = 92;
  const int bw = (gx1 - gx0) / 13;
  for(int c = 1; c <= 13; c++)
  {
    const int x = gx0 + (c - 1) * bw;
    const int h = (int)(load[c] / worst * (gy1 - gyTop));
    const bool mine = c == myCh;
    const bool rec = c == best;
    uint32_t col = rec ? C_ACCENT : mine ? C_WARN : 0x2C5A52u;
    if(h > 2) canvas.fillRoundRect(x + 1, gy1 - h, bw - 2, h, 2, col);
    else canvas.fillRoundRect(x + 1, gy1 - 2, bw - 2, 2, 1, C_RING);
    // numero do canal
    char cc[4]; snprintf(cc, sizeof(cc), "%d", c);
    gfxText(cc, x + bw / 2, gy1 + 14, FxInter13, mine || rec ? col : C_MUTED);
  }
  // legenda
  char l1[48];
  if(myCh) snprintf(l1, sizeof(l1), T("Your channel: %d","Seu canal: %d","Tu canal: %d"), myCh);
  else strlcpy(l1, T("Not connected","Não conectado","No conectado"), sizeof(l1));
  gfxText(l1, CX, 286, FontSmall, C_WARN);
  char l2[48]; snprintf(l2, sizeof(l2), T("Freest: channel %d","Mais livre: canal %d","Más libre: canal %d"), best);
  gfxText(l2, CX, 312, FontSmall, C_ACCENT);
  gfxText(T("hold: networks","segure: ver redes","mantén: redes"), CX, 334, FxInter13, C_MUTED);
}

// ================= Visual realista: espectro montado com a varredura de verdade =================
// Cada rede vira a curva tipica de um canal de 20 MHz, na altura do sinal medido. Embaixo, a cascata das ultimas varreduras.
static const int SP_W = 180, HIST_N = 24;
static uint8_t *cascade = nullptr; static int histN = 0; static uint32_t histAt = 0;

static float chX(float ch) { return 62 + (ch - 1) * 21.0f; }

static void spectrum(float *v)
{
  for(int i = 0; i < SP_W; i++) v[i] = 0.02f;
  const ScanEntry *e; const int n = netScanResults(&e);
  for(int k = 0; k < n; k++)
  {
    const float h = constrain((e[k].rssi + 95) / 55.0f, 0.04f, 1.0f);
    for(int i = 0; i < SP_W; i++)
    {
      const float ch = 1 + (i * 2 - 62) / 21.0f, d = fabsf(ch - e[k].channel);
      v[i] = max(v[i], h / (1 + expf((d - 1.95f) * 7)));   // 20 MHz = 4 canais de largura
    }
  }
}

static uint32_t heatRgb(float v)
{
  static const struct { float p; uint8_t r, g, b; } K[] = {{0, 6, 10, 26}, {.14f, 12, 34, 92}, {.34f, 20, 120, 170}, {.55f, 90, 210, 120}, {.75f, 250, 220, 70}, {1, 255, 90, 40}};
  int a = 1; while(a < 5 && v > K[a].p) a++;
  const float t = constrain((v - K[a - 1].p) / (K[a].p - K[a - 1].p), 0.0f, 1.0f);
  auto m = [&](uint8_t x, uint8_t y) { return (uint32_t)(x + (y - x) * t); };
  return (m(K[a - 1].r, K[a].r) << 16) | (m(K[a - 1].g, K[a].g) << 8) | m(K[a - 1].b, K[a].b);
}

static int freest()
{
  uint8_t ap[14]; int8_t rssi[14]; netChannelLoad(ap, rssi);
  int best = 1; float bl = 1e9f;
  for(int c : {1, 6, 11})   // so os tres que nao se sobrepoem
  {
    float l = 0; for(int d = -4; d <= 4; d++) { const int q = c + d; if(q >= 1 && q <= 13 && ap[q]) l += ap[q] * (1 - fabsf((float)d) / 5) * constrain((rssi[q] + 95) / 40.0f, 0.1f, 1.0f); }
    if(l < bl - 0.01f) { bl = l; best = c; }
  }
  return best;
}

static void drawSpectrum()
{
  const ScanEntry *e; const int n = netScanResults(&e);
  float v[SP_W]; spectrum(v);
  if(!cascade) { cascade = (uint8_t *)heap_caps_malloc(SP_W * HIST_N, MALLOC_CAP_SPIRAM); if(cascade) memset(cascade, 0, SP_W * HIST_N); }
  if(cascade && n && !netScanRunning() && histAt != scanAt)   // uma linha por varredura concluida
  {
    histAt = scanAt; memmove(cascade + SP_W, cascade, SP_W * (HIST_N - 1));
    for(int i = 0; i < SP_W; i++) cascade[i] = (uint8_t)(min(1.0f, v[i]) * 255);
    if(histN < HIST_N) histN++;
  }
  gfxPhoto("bg_graphite", 0x20262Cu, 0x15191Du, 0x0B0D10u);
  char b[56];
  gfxText("2.4 GHz", CX, 48, FxR15, 0xAEB7BFu);
  if(!n) strlcpy(b, netScanRunning() ? T("Scanning networks…","Procurando redes…","Buscando redes…") : T("No networks found","Nenhuma rede encontrada","Sin redes"), sizeof(b));
  else snprintf(b, sizeof(b), T("Channel %d is the freest","Canal %d é o mais livre","El canal %d es el más libre"), freest());
  gfxTextFit(b, CX, 74, 262, FontSmall, 0xFFFFFFu);
  const int base = 204;
  static const int DB[] = {-40, -60, -80};
  for(int q = 0; q < 3; q++)
  {
    const int y = base - (int)((DB[q] + 95) / 55.0f * 100); gfxRule(CX, y, gfxRoundHalfWidth(y, 10), 28);
    snprintf(b, sizeof(b), "%d", DB[q]); gfxText(b, CX + gfxRoundHalfWidth(y - 8, 16), y - 8, FxR11, 0x98A3ADu, middle_right);
  }
  float y[SP_W]; for(int i = 0; i < SP_W; i++) y[i] = base - v[i] * 100;
  gfxGraph(y, SP_W, 1, 359, base, 0x5AB4F0u, 120, 0.8f);
  // cascata
  uint16_t *buf = (uint16_t *)canvas.getBuffer();
  for(int yy = 208; yy < 208 + HIST_N * 3; yy++)
  {
    const int row = (yy - 208) / 3, hw = gfxRoundHalfWidth(yy, 0);
    for(int x = CX - hw; x < CX + hw; x++)
    {
      const float c = cascade && row < histN ? cascade[row * SP_W + min(SP_W - 1, x / 2)] / 255.0f : 0;
      buf[yy * LCD_W + x] = gfxBlend(buf[yy * LCD_W + x], heatRgb(c), 255);
    }
  }
  const int my = netMyChannel();
  for(int c : {1, 6, 11})
  {
    const int x = (int)chX(c); snprintf(b, sizeof(b), "%d", c);
    gfxSeg(x, 281, x, 287, 0.7f, 0.7f, 0xFFFFFFu);
    gfxText(b, x, 299, FontSmall, 0xFFFFFFu);
  }
  if(my) { snprintf(b, sizeof(b), T("you: channel %d","você: canal %d","tú: canal %d"), my); gfxText(b, CX, 325, FxR15, 0xAEB7BFu); }
}

static void drawNets()
{
  const ScanEntry *e; const int n = netScanResults(&e);
  gfxPhoto("bg_graphite", 0x20262Cu, 0x15191Du, 0x0B0D10u);
  char b[40], my[33] = ""; if(netConnected()) strlcpy(my, WiFi.SSID().c_str(), sizeof(my));
  snprintf(b, sizeof(b), n == 1 ? T("%d network","%d rede","%d red") : T("%d networks","%d redes","%d redes"), n + netScanHidden()); gfxText(b, CX, 50, FontSmall, 0xAEB7BFu);
  for(int i = 0; i < 5 && i + scroll < n; i++)
  {
    const ScanEntry &w = e[i + scroll];
    const int y = 96 + i * 46, dy = abs(y - CY) + 16, hw = min(142, (int)sqrtf(174.0f * 174 - dy * dy) - 6);
    if(i) gfxRule(CX, y - 23, min(hw, gfxRoundHalfWidth(y - 23, 18)), 42);
    snprintf(b, sizeof(b), "%d dBm", w.rssi); const int rw = gfxTextWidth(b, FxR15); gfxText(b, CX + hw, y, FxR15, 0xDFE4E8u, middle_right);
    gfxTextFit(w.ssid, CX - hw, y - 9, 2 * hw - rw - 12, FontSmall, my[0] && !strcmp(my, w.ssid) ? 0xFFC061u : 0xFFFFFFu, middle_left);
    snprintf(b, sizeof(b), T("channel %d%s","canal %d%s","canal %d%s"), w.channel, w.secure ? "" : T(" · open"," · aberta"," · abierta")); gfxTextFit(b, CX - hw, y + 11, 2 * hw - rw - 12, FxR15, 0x98A3ADu, middle_left);
  }
}

void wifiDraw()
{
  if(feat.sStyle == 0) { if(page == 1) drawNets(); else drawSpectrum(); return; }
  if(page == 1) drawChannels(); else drawList();
}

void wifiScroll(int d)
{
  if(page != (feat.sStyle ? 0 : 1)) return;
  const ScanEntry *e; const int n = netScanResults(&e);
  scroll = constrain(scroll + d, 0, max(0, n - (feat.sStyle ? 6 : 5)));
}
