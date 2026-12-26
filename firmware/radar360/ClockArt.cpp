#include "ClockArt.h"
#include "ClockHour.h"
#include "Gfx.h"
#include "Pack.h"
#include "Lang.h"
#include "Feat.h"
#include "Config.h"
#include "Units.h"
#include "Net.h"
#include "Flights.h"
#include <esp_heap_caps.h>
#include <math.h>

// Cada fundo usa memoria grande so enquanto esta na tela: tudo sai de artAlloc e volta em artDrop.
static void *mem[10]; static int memN = 0;
static uint8_t cur = 255;             // relogio que esta na memoria
static bool ready = false, failed = false;
static uint32_t usedAt = 0, failAt = 0;

static void *artAlloc(size_t n)
{
  if(memN >= 10) return nullptr;
  void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM); if(p) mem[memN++] = p; return p;
}
static uint8_t *artGray(const char *name, int w, int h) { if(memN >= 10) return nullptr; uint8_t *p = sheetGray(name, w, h); if(p) mem[memN++] = p; return p; }
static void artDrop() { while(memN) heap_caps_free(mem[--memN]); ready = false; }
void artTrim() { if(memN && millis() - usedAt > 5000) { artDrop(); cur = 255; } hourTrim(); }

// ---- Ajudantes ----
static inline uint32_t hsh(uint32_t i) { i = (i ^ 61) ^ (i >> 16); i *= 9; i ^= i >> 4; i *= 0x27D4EB2Du; i ^= i >> 15; return i; }
static inline float rnd(uint32_t i) { return (hsh(i * 2654435761u + 77) & 0xFFFF) / 65535.0f; }
static inline float sstep(float a, float b, float x) { const float t = constrain((x - a) / (b - a), 0.0f, 1.0f); return t * t * (3 - 2 * t); }
static inline float n1(float x, uint32_t seed) { const int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); return rnd(i + 4096 + seed * 7919) * (1 - f) + rnd(i + 4097 + seed * 7919) * f; }
static inline float n2(float x, float y, uint32_t seed) { const int j = (int)floorf(y); float f = y - j; f = f * f * (3 - 2 * f); return n1(x, seed + (j & 255) * 131) * (1 - f) + n1(x, seed + ((j + 1) & 255) * 131) * f; }
static inline float secs(uint32_t mod) { return (millis() % mod) / 1000.0f; }
static const uint8_t BAY[16] = {0, 4, 1, 5, 6, 2, 7, 3, 1, 5, 0, 4, 7, 3, 6, 2};
static inline uint16_t *fb() { return (uint16_t *)canvas.getBuffer(); }
static inline void addPx(uint16_t &p, int r, int g, int b, int d)   // soma luz, com pontilhado
{
  const uint16_t v = __builtin_bswap16(p);
  int R = ((v >> 11) << 3) + r + d, G = (((v >> 5) & 63) << 2) + g + (d >> 1), B = ((v & 31) << 3) + b + d;
  if(R > 255) R = 255; if(G > 255) G = 255; if(B > 255) B = 255;
  p = __builtin_bswap16((uint16_t)((R >> 3) << 11 | (G >> 2) << 5 | (B >> 3)));
}
static inline void screenPx(uint16_t &p, int r, int g, int b, int d)   // luz que satura devagar, como numa foto
{
  const uint16_t v = __builtin_bswap16(p); int R = (v >> 11) << 3, G = ((v >> 5) & 63) << 2, B = (v & 31) << 3;
  R += ((255 - R) * r >> 8) + d; G += ((255 - G) * g >> 8) + (d >> 1); B += ((255 - B) * b >> 8) + d;
  if(R > 255) R = 255; if(G > 255) G = 255; if(B > 255) B = 255;
  p = __builtin_bswap16((uint16_t)((R >> 3) << 11 | (G >> 2) << 5 | (B >> 3)));
}
#define DITH(x, y) BAY[(((y) & 3) << 2) | ((x) & 3)]

static const char *const WD[3][7] = {{"Sun","Mon","Tue","Wed","Thu","Fri","Sat"},{"dom","seg","ter","qua","qui","sex","sáb"},{"dom","lun","mar","mié","jue","vie","sáb"}};
static void shortDate(char *b, size_t n, const Now &w, int maxW, const uint8_t *font)
{
  static const char *const D[3][7] = {{"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"},{"domingo","segunda","terça","quarta","quinta","sexta","sábado"},{"domingo","lunes","martes","miércoles","jueves","viernes","sábado"}};
  static const char *const M[3][12] = {{"January","February","March","April","May","June","July","August","September","October","November","December"},
    {"janeiro","fevereiro","março","abril","maio","junho","julho","agosto","setembro","outubro","novembro","dezembro"},{"enero","febrero","marzo","abril","mayo","junio","julio","agosto","septiembre","octubre","noviembre","diciembre"}};
  if(!w.valid) strlcpy(b, T("Waiting for time…","Aguardando a hora…","Esperando la hora…"), n);
  else if(!netConnected()) strlcpy(b, T("No network","Sem rede","Sin red"), n);
  else if(uiLang == LANG_EN) snprintf(b, n, "%s, %s %d", D[0][w.t.tm_wday], M[0][w.t.tm_mon], w.t.tm_mday);
  else snprintf(b, n, "%s, %d de %s", D[uiLang][w.t.tm_wday], w.t.tm_mday, M[uiLang][w.t.tm_mon]);
  if(!w.valid || !netConnected() || gfxTextWidth(b, font) <= maxW) return;
  if(uiLang == LANG_EN) snprintf(b, n, "%s, %s %d", WD[0][w.t.tm_wday], M[0][w.t.tm_mon], w.t.tm_mday); else snprintf(b, n, "%s, %d de %s", WD[uiLang][w.t.tm_wday], w.t.tm_mday, M[uiLang][w.t.tm_mon]);   // comprida: dia da semana abreviado
}

// ================= Ano Novo =================
static uint32_t demoAt = 0; static bool demo = false;
static const uint32_t DEMO_COUNT = 11000, DEMO_SHOW = 25000;
void artDemo() { demoAt = millis(); demo = true; }
bool artDemoOn() { if(demo && millis() - demoAt > DEMO_COUNT + DEMO_SHOW) demo = false; return demo; }
bool artNewYearNow(const struct tm &t) { return (t.tm_mon == 11 && t.tm_mday == 31 && t.tm_hour == 23 && t.tm_min == 59 && t.tm_sec >= 45) || (t.tm_mon == 0 && t.tm_mday == 1 && t.tm_hour == 0 && t.tm_min < 10); }

static const int HZ = 226, LW = 91, LH = 58;   // linha da agua; luz difusa em 1/4 do tamanho
static uint16_t *glo = nullptr; static uint8_t *numSheet = nullptr;
static const uint8_t FC[7][3] = {{255,196,96},{255,92,70},{110,190,255},{150,255,170},{255,130,210},{255,240,215},{190,140,255}};

static void spark(float x0, float y0, float x1, float y1, int r, int g, int b, float a)   // risco de luz: apagado em 0, forte em 1
{
  uint16_t *buf = fb(); const float dx = x1 - x0, dy = y1 - y0; const bool st = fabsf(dy) > fabsf(dx); const int n = max(1, (int)ceilf(max(fabsf(dx), fabsf(dy))));
  const float ix = dx / n, iy = dy / n; float x = x0, y = y0; const int A = (int)(a * 256);
  for(int i = 1; i <= n; i++)
  {
    x += ix; y += iy; const int k = A * i / n; int X, Y; float f;
    if(st) { Y = (int)y; X = (int)floorf(x - 0.5f); f = x - 0.5f - X; } else { X = (int)x; Y = (int)floorf(y - 0.5f); f = y - 0.5f - Y; }
    const int w1 = (int)(k * f), w0 = k - w1, X2 = st ? X + 1 : X, Y2 = st ? Y : Y + 1;
    if((unsigned)X < LCD_W && (unsigned)Y < (unsigned)HZ) addPx(buf[Y * LCD_W + X], r * w0 >> 8, g * w0 >> 8, b * w0 >> 8, 0);
    if((unsigned)X2 < LCD_W && (unsigned)Y2 < (unsigned)HZ) addPx(buf[Y2 * LCD_W + X2], r * w1 >> 8, g * w1 >> 8, b * w1 >> 8, 0);
  }
}
static inline void glow(float x, float y, int r, int g, int b, float e)
{
  const int i = (int)(x / 4), j = (int)(y / 4); if((unsigned)i >= (unsigned)LW - 1 || (unsigned)j >= (unsigned)LH - 1) return;
  uint16_t *q = glo + (j * LW + i) * 3; q[0] = min(16000, q[0] + (int)(r * e)); q[1] = min(16000, q[1] + (int)(g * e)); q[2] = min(16000, q[2] + (int)(b * e));
}

static void fireworks(uint32_t ms, int N, uint32_t P)
{
  memset(glo, 0, LW * LH * 6);
  uint16_t *buf = fb(); const float t = (ms % 3600000) / 1000.0f; const int tw = ms / 55;
  for(int s = 0; s < N; s++)
  {
    const uint32_t tt = ms + s * (P / N) + s * 13700, i = tt / P; const float a = (tt % P) / 1000.0f; const uint32_t sd = i * 31 + s * 7717 + 5;
    const float x = 78 + rnd(sd) * 204, y = 52 + rnd(sd + 1) * 74, ty = rnd(sd + 4), up = 0.85f;
    const uint8_t *co = FC[hsh(sd + 2) % 7], *c2 = FC[hsh(sd + 3) % 7];
    if(a < up)
    {
      const float u = a / up, yy = HZ - (HZ - y) * (1 - (1 - u) * (1 - u)), dr = rnd(sd + 5) - 0.5f, xx = x + (1 - u) * dr * 26;
      spark(xx + dr * 3, yy + 26, xx, yy, 255, 200, 130, 0.9f); glow(xx, yy, 255, 190, 120, 1.2f); continue;
    }
    const float b = a - up; const bool wil = ty > 0.66f, ring = ty < 0.16f; const float L = wil ? 2.9f : 1.9f; if(b > L) continue;
    const int n = wil ? 96 : ring ? 48 : 128; const float V = (wil ? 100 : ring ? 104 : 138) * (0.8f + rnd(sd + 6) * 0.35f), K = wil ? 1.55f : 1.9f, G = wil ? 24 : 19;
    const float fade = min(1.0f, 1.35f * powf(max(0.0f, 1 - b / L), wil ? 0.8f : 1.0f));
    const float b0 = max(0.0f, b - (wil ? 0.55f : 0.2f) * min(1.0f, b * 3 + 0.1f)), e1 = (1 - expf(-K * b)) / K, e0 = (1 - expf(-K * b0)) / K, g1 = G * b * b / 2, g0 = G * b0 * b0 / 2;
    if(b < 0.35f)   // clarao da explosao
    {
      const float f = 1 - b / 0.35f;
      for(int j = max(0, (int)(y - 120) / 4); j < LH - 1; j++) for(int k = max(0, (int)(x - 120) / 4); k < min(LW - 1, (int)(x + 120) / 4); k++)
      { const float d = hypotf(k * 4 + 2 - x, j * 4 + 2 - y) / 120; if(d < 1) { const float q = (1 - d) * (1 - d); glow(k * 4 + 1, j * 4 + 1, co[0], co[1], co[2], f * (q * q * 0.8f + q * 0.42f)); } }
    }
    const float hot = max(0.0f, 1 - b * 2.6f), rise = min(1.0f, 0.3f + b * 2.2f), spread = min(1.0f, 0.12f + b * 2.6f); const bool late = b > L * 0.5f;
    for(int k = 0; k < n; k++)
    {
      const uint32_t h = hsh(sd * 977 + k * 131), h2 = hsh(h); const float an = (h & 0xFFFF) * (TWO_PI / 65536), z = (h2 & 0xFFFF) / 32768.0f - 1;
      const float v = V * (ring ? 1 : sqrtf(1 - z * z) * (0.82f + (h2 >> 16 & 255) * 0.0007f)), cx = cosf(an) * v, cy = sinf(an) * v * (ring ? 0.42f : 1);
      float A = fade * (0.55f + (h >> 16 & 255) * 0.00176f) * rise; if(late && hsh(h + tw) % 10 < 4) A *= 0.4f;
      const uint8_t *c = wil ? FC[0] : (k & 1) && ty > 0.4f ? c2 : co; const int r = c[0] + (255 - c[0]) * hot, g = c[1] + (255 - c[1]) * hot, bl = c[2] + (255 - c[2]) * hot;
      const float x1 = x + cx * e1, y1 = y + cy * e1 + g1, x0 = x + cx * e0, y0 = y + cy * e0 + g0;
      spark(x0, y0, x1, y1, r, g, bl, A * (wil ? 0.95f : 1.0f));
      if(!wil && A > 0.2f) { const int X = (int)x1, Y = (int)y1, q = (int)(A * 150); for(int d = 0; d < 3; d++) { const int xx = X + (d == 1) - (d == 2), yy = Y + (d == 0); if((unsigned)xx < LCD_W && (unsigned)yy < (unsigned)HZ) addPx(buf[yy * LCD_W + xx], r * q >> 8, g * q >> 8, bl * q >> 8, 0); } }
      glow(x1, y1, r, g, bl, A * spread * (wil ? 1.0f : 0.95f)); if(wil) glow((x0 + x1) / 2, (y0 + y1) / 2, r, g, bl, A * spread * 0.6f);
      // reflexo na agua, achatado e tremido
      const float ry = HZ + (HZ - 4 - y1) / 1.35f; if(ry > HZ && ry < 330)
      {
        const float dy = ry - HZ; const int X = (int)(x1 + sinf(dy * 0.55f + t * 2.4f) * (1 + dy * 0.05f)), Y = (int)ry, q = (int)(A * 300 * (1 - dy / 130));
        if(q > 0 && X > 1 && X < LCD_W - 2) for(int d = -1; d <= 1; d++) addPx(buf[Y * LCD_W + X + d], r * (d ? q / 2 : q) >> 8, g * (d ? q / 2 : q) >> 8, bl * (d ? q / 2 : q) >> 8, 0);
      }
    }
  }
  // luz difusa: borra e soma (ceu e reflexo)
  static uint16_t line[LW * 3], above[LW * 3];
  for(int p = 0; p < 3; p++)
  {
    memset(above, 0, sizeof(above));
    for(int j = 0; j < LH; j++)
    {
      uint16_t *q = glo + j * LW * 3; const uint16_t *nx = j + 1 < LH ? q + LW * 3 : line; if(j + 1 >= LH) memset(line, 0, sizeof(line));
      uint16_t pv[3] = {0, 0, 0};
      for(int i = 0; i < LW * 3; i++) { const uint16_t c = q[i]; const int r = i + 3 < LW * 3 ? q[i + 3] : 0; const int l = pv[i % 3]; pv[i % 3] = c; q[i] = (l + r + 2 * c + 2) / 4; }
      for(int i = 0; i < LW * 3; i++) { const uint16_t c = q[i]; const int dn = nx[i]; q[i] = (above[i] + dn + 2 * c + 2) / 4; above[i] = c; }
    }
  }
  for(int y = 0; y < 330; y++)
  {
    float sy, k; int sh = 0;
    if(y < HZ) { sy = y; k = 1; } else { const float d = y - HZ; sy = HZ - 4 - d * 1.35f; k = 1.5f * (1 - d / 120); sh = lroundf(sinf(d * 0.55f + t * 2.4f) * (1 + d * 0.05f) + sinf(d * 0.21f - t * 1.7f) * (1 + d * 0.03f)); }
    if(sy < 2 || k <= 0) continue;
    const float fy = sy / 4 - 0.5f; const int j = max(0, (int)fy), wy = (int)(constrain(fy - j, 0.0f, 1.0f) * 16), K = (int)(k * 256);
    const uint16_t *q0 = glo + j * LW * 3, *q1 = q0 + LW * 3; uint16_t *d = buf + y * LCD_W;
    const int hw = gfxRoundHalfWidth(y) + 1, X0 = max(4, CX - hw), X1 = min(LCD_W - 6, CX + hw);
    int ci = -1, a[3], st[3]; bool on = false;
    for(int x = X0; x <= X1; x++)
    {
      const int X = constrain(x + sh - 2, 0, LCD_W - 6), i = X >> 2, f = X & 3;
      if(i != ci) { ci = i; on = false; for(int c = 0; c < 3; c++) { const int l = (q0[i * 3 + c] * (16 - wy) + q1[i * 3 + c] * wy) * K >> 12, r = (q0[i * 3 + 3 + c] * (16 - wy) + q1[i * 3 + 3 + c] * wy) * K >> 12; a[c] = l; st[c] = r - l; on |= l > 0 || r > 0; } }
      if(on) addPx(d[x], min(255, a[0] + (st[0] * f >> 2)), min(255, a[1] + (st[1] * f >> 2)), min(255, a[2] + (st[2] * f >> 2)), 0);
    }
  }
}

static void drawNewYear(const Now &n)
{
  if(!ready) { glo = (uint16_t *)artAlloc(LW * LH * 6); numSheet = artGray("num_fina", 924, 104); ready = glo; }
  int phase = 0; float left = 0; int year = n.t.tm_year + 1901;
  if(artDemoOn()) { const uint32_t e = millis() - demoAt; phase = e < DEMO_COUNT ? 1 : 2; left = (DEMO_COUNT - (float)e) / 1000; if(left > 10) phase = 0; if(n.t.tm_mon == 0 && n.t.tm_mday < 3) year--; }
  else if(n.valid && n.t.tm_mon == 11 && n.t.tm_mday == 31 && n.t.tm_hour == 23 && n.t.tm_min == 59 && n.t.tm_sec >= 50) { phase = 1; left = 60 - hourSecond(n.t); }
  else if(n.valid && n.t.tm_mon == 0 && n.t.tm_mday == 1) { year--; phase = n.t.tm_hour == 0 && n.t.tm_min < 10 ? 2 : 3; }
  const uint32_t k = gfxHash(3, "anonovo");
  if(!gfxLayer(k)) { gfxPhoto("bg_city", 0x070A16u, 0x141A2Eu, 0x05070Eu); gfxShade(235, 280, 0x03050Cu, 0, 120); gfxShade(280, LCD_H, 0x03050Cu, 120, 135); gfxLayerSave(k); }
  if(ready) fireworks(millis(), phase == 2 ? 8 : phase == 1 ? 1 : 3, phase == 2 ? 3400 : phase == 1 ? 6500 : 5600);
  char b[64];
  if(phase == 1)
  {
    const int c = constrain((int)ceilf(left), 1, 10); const float u = 1 - (c - left), q = max(0.0f, 1 - (1 - u) * 4), z = 150 * (1 + 0.16f * q * q);
    snprintf(b, sizeof(b), "%d", c);
    for(int pass = 0; pass < 2; pass++)
    {
      const uint32_t col = pass ? 0xFFFFFFu : 0x000000u; const uint8_t al = pass ? 255 : 90; const float o = pass ? 0 : 2.5f;
      if(pass) INK_BEGIN();
      if(c == 10) { sheetDigit(numSheet, 84, 1, 180 - z * 0.29f + o, 112 + o, z, col, al); sheetDigit(numSheet, 84, 0, 180 + z * 0.19f + o, 112 + o, z, col, al); } else sheetDigit(numSheet, 84, c, 180 + o, 112 + o, z, col, al);
      if(pass) INK_END(b);
    }
    snprintf(b, sizeof(b), T("until %d","para %d","para %d"), year); gfxTextShadow(b, CX, 282, FxR26, 0xFFFFFFu);
    snprintf(b, sizeof(b), "23:59:%02d", 60 - c); gfxTextShadow(b, CX, 314, FontSmall, 0xC9D0DAu); return;
  }
  if(phase == 2)
  {
    snprintf(b, sizeof(b), "%d", year); gfxTextShadow(b, CX, 276, FxClockL, 0xFFFFFFu);
    gfxTextShadow(T("Happy New Year","Feliz Ano Novo","Feliz Año Nuevo"), CX, 322, FontSmall, 0xFFE2ACu); return;
  }
  const bool rim = hourOnRim(); if(!rim || !n.valid) hourDraw(HS_NEWYEAR, n.t, n.valid);   // com ponteiros, o texto fica por baixo
  if(!n.valid) return;
  if(phase == 3) snprintf(b, sizeof(b), T("Happy %d","Feliz %d","Feliz %d"), year);
  else
  {
    static const uint16_t CUM[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334}; const int Y = n.t.tm_year + 1900; const bool leap = (Y % 4 == 0 && Y % 100) || Y % 400 == 0;
    const int day = CUM[n.t.tm_mon] + n.t.tm_mday - 1 + (leap && n.t.tm_mon > 1), mins = ((leap ? 366 : 365) - day) * 1440 - n.t.tm_hour * 60 - n.t.tm_min, d = mins / 1440, h = mins / 60 % 24;
    if(d) snprintf(b, sizeof(b), T(d > 1 ? "%d in %d days %d h" : "%d in %d day %d h", d > 1 ? "%d em %d dias e %d h" : "%d em %d dia e %d h", d > 1 ? "%d en %d días y %d h" : "%d en %d día y %d h"), year, d, h);
    else if(h) snprintf(b, sizeof(b), T("%d in %d h %d min","%d em %d h %d min","%d en %d h %d min"), year, h, mins % 60);
    else snprintf(b, sizeof(b), T("%d in %d min","%d em %d min","%d en %d min"), year, mins);
  }
  if(!netConnected()) strlcpy(b, T("No network","Sem rede","Sin red"), sizeof(b));
  gfxTextShadowFit(b, CX, hourSubY(321, n.t), 204, FontSmall, 0xDFE4ECu);
  if(rim) hourDraw(HS_NEWYEAR, n.t, true);
}

// ================= Terra =================
static const int TW = 640, TH = 320, ER = 144; static const float EX = 180, EY = 228.6f, TILT = -0.24f;
static uint32_t *tex = nullptr, *emap = nullptr;   // textura R|G|B|luzes; mapa: longitude (10.5 bits), latitude (9.5), borda (3)
static uint8_t *enz = nullptr; static float earthLon = 0;
struct Lit { int16_t r, g, b, city, ar, ag, ab; }; struct EarthTab { Lit L[256]; uint8_t halo[256][3], rim[256]; }; static EarthTab *eat = nullptr;
static const int HALO = 22, ED = (ER + HALO) * 2 + 2;

static bool earthInit()
{
  tex = (uint32_t *)artAlloc(TW * TH * 4); emap = (uint32_t *)artAlloc(ED * ED * 4); enz = (uint8_t *)artAlloc(ED * ED); eat = (EarthTab *)artAlloc(sizeof(EarthTab)); if(!tex || !emap || !enz || !eat) return false;
  if(!jpgEach("earth_day", TW, TH, [](void *, int x, int y, const uint8_t *c) { tex[y * TW + x] = (uint32_t)c[0] | (uint32_t)c[1] << 8 | (uint32_t)c[2] << 16; }, nullptr)) return false;
  if(!jpgEach("earth_night", TW, TH, [](void *, int x, int y, const uint8_t *c) { if(c[1] > 5) tex[y * TW + x] |= (uint32_t)c[1] << 24; }, nullptr)) return false;
  const float ca = cosf(TILT), sa = sinf(TILT);
  for(int j = 0; j < ED; j++) for(int i = 0; i < ED; i++)
  {
    const float nx = (i + 0.5f - ED / 2) / ER, ny = -(j + 0.5f - ED / 2) / ER, r2 = nx * nx + ny * ny; uint32_t &m = emap[j * ED + i]; uint8_t &z = enz[j * ED + i]; m = 0; z = 0;
    if(r2 < 1)
    {
      const float nz = sqrtf(1 - r2), my = ny * ca + nz * sa, mz = -ny * sa + nz * ca, lat = asinf(constrain(my, -1.0f, 1.0f)), lon = atan2f(nx, mz);
      const int u = (int)((lon / TWO_PI + 0.5f) * TW * 32) % (TW * 32), v = constrain((int)(((0.5f - lat / PI) * TH - 0.5f) * 32), 0, (TH - 1) * 32 - 1);
      m = 1u << 31 | (uint32_t)u << 14 | v; z = (uint8_t)(nz * 255);
    }
    else
    {
      const float r = sqrtf(r2), e = expf(-(r - 1) * 26) * min(1.0f, (1 + HALO / (float)ER - r) * 20); if(e < 0.012f) continue;
      float a = atan2f(ny, nx) / TWO_PI; if(a < 0) a += 1; m = 1u << 30 | (uint32_t)((int)(a * 256) & 255) << 8 | (uint32_t)(min(1.0f, e) * 255);
    }
  }
  return true;
}

static void earthDraw(float lon, const float S[3])
{
  // Sol visto da camera
  const float cl = cosf(lon), sl = sinf(lon), ca = cosf(TILT), sa = sinf(TILT); const float vx = S[0] * cl - S[2] * sl, vz = S[0] * sl + S[2] * cl, sx = vx, sy = S[1] * ca - vz * sa, sz = S[1] * sa + vz * ca;
  // tabelas pela altura do Sol naquele ponto: ganho do dia, luzes da noite e ar iluminado
  auto &L = eat->L; auto &halo = eat->halo; auto &rim = eat->rim;
  for(int i = 0; i < 256; i++)
  {
    const float l = i / 127.5f - 1, day = sstep(-0.10f, 0.22f, l), w = sstep(0, 0.3f, l), k = (0.12f + 1.05f * max(l, 0.0f)) * day, nt = 1 - day, at = 0.10f + 0.95f * sstep(-0.25f, 0.35f, l), rd = 0.5f * (1 - sstep(0, 0.22f, fabsf(l)));
    L[i].r = 256 * (k + 0.05f * nt); L[i].g = 256 * (k * (0.55f + 0.43f * w) + 0.075f * nt); L[i].b = 256 * (k * (0.32f + 0.63f * w) + 0.12f * nt); L[i].city = 256 * nt;
    L[i].ar = 255 * (0.25f * at + 0.95f * rd); L[i].ag = 255 * (0.52f * at + 0.36f * rd); L[i].ab = 255 * (at + 0.12f * rd);
    const float a = i * TWO_PI / 256, q = 255 * (0.07f + 0.75f * sstep(-0.35f, 0.55f, cosf(a) * sx + sinf(a) * sy)); halo[i][0] = 0.24f * q; halo[i][1] = 0.5f * q; halo[i][2] = q;
    rim[i] = 255 * powf(1 - i / 255.0f, 2.6f);
  }
  const int lo = (int)(fmodf(lon / TWO_PI + 2, 1.0f) * TW * 32), X0 = (int)EX - ED / 2, Y0 = (int)roundf(EY) - ED / 2; uint16_t *buf = fb();
  for(int j = max(0, -Y0); j < ED && Y0 + j < LCD_H; j++)
  {
    const int y = Y0 + j, hw = gfxRoundHalfWidth(y) + 1; const uint32_t *m = emap + j * ED; const uint8_t *z = enz + j * ED; uint16_t *d = buf + y * LCD_W;
    const float ny = -(j + 0.5f - ED / 2) / ER; const int top = 256 * (1 - 0.45f * sstep(0.35f, 0.9f, (180 - y) / 180.0f));
    const float l0 = (ny * sy + 1) * 127.5f, dl = sx * 127.5f / ER, lz = sz * 0.5f;
    for(int i = max(0, CX - hw - X0); i < min(ED, CX + hw - X0); i++)
    {
      const uint32_t v = m[i]; if(!v) continue; const int x = X0 + i;
      if(!(v >> 31)) { const uint8_t *h = halo[v >> 8 & 255]; const int e = v & 255; addPx(d[x], h[0] * e >> 8, h[1] * e >> 8, h[2] * e >> 8, DITH(x, y)); continue; }
      int u = (v >> 14 & 0x7FFF) + lo; if(u >= TW * 32) u -= TW * 32; const int tv = v & 0x3FFF, iu = u >> 5, fu = u & 31, iv = tv >> 5, fv = tv & 31;
      const uint32_t *t0 = tex + iv * TW, *t1 = t0 + TW; const int iu1 = iu + 1 == TW ? 0 : iu + 1;
      const uint32_t w11 = fu * fv >> 2, w10 = (fu << 3) - w11, w01 = (fv << 3) - w11, w00 = 256 - w10 - w01 - w11, a = t0[iu], b = t0[iu1], c = t1[iu], e = t1[iu1], M = 0x00FF00FFu;
      const uint32_t rb = ((a & M) * w00 + (b & M) * w10 + (c & M) * w01 + (e & M) * w11) >> 8 & M, ga = ((a >> 8 & M) * w00 + (b >> 8 & M) * w10 + (c >> 8 & M) * w01 + (e >> 8 & M) * w11) >> 8 & M;
      const Lit &q = L[constrain((int)(l0 + (i + 0.5f - ED / 2) * dl + z[i] * lz), 0, 255)]; const int f = rim[z[i]], cy = (ga >> 16) * q.city >> 8;
      const int R = (((int)(rb & 255) * q.r >> 8) + cy + (f * q.ar >> 8) + 1) * top >> 8, G = (((int)(ga & 255) * q.g >> 8) + (cy * 189 >> 8) + (f * q.ag >> 8) + 2) * top >> 8, B = (((int)(rb >> 16) * q.b >> 8) + (cy * 107 >> 8) + (f * q.ab >> 8) + 4) * top >> 8;
      d[x] = gfxPack(min(255, R), min(255, G), min(255, B), x, y);
    }
  }
}

static void drawEarth(const Now &n)
{
  if(!ready && !failed) { ready = earthInit(); failed = !ready; }
  // posicao do Sol: declinacao e longitude onde e meio-dia
  const time_t now = n.valid ? time(nullptr) : 1766000000; const double u = now / 86400.0 + 2440587.5 - 2451545.0; const float g = fmod(357.528 + 0.9856003 * u, 360) * DEG_TO_RAD, la = (fmod(280.46 + 0.9856474 * u, 360) + 1.915 * sinf(g)) * DEG_TO_RAD;
  const float de = asinf(sinf(0.40909f) * sinf(la)), so = (43200 - (int)(now % 86400)) / 240.0f * DEG_TO_RAD, S[3] = {cosf(de) * sinf(so), sinf(de), cosf(de) * cosf(so)};
  const bool still = feat.earthMode == 1;
  const uint32_t k = gfxHash(gfxHash(3, "terra"), still ? (int)(now / 60) ^ (int)(feat.lon * 8) : -1);
  if(!gfxLayer(k))
  {
    canvas.fillScreen(0x000000u);
    for(int i = 0; i < 190; i++) { const float a = rnd(i) * TWO_PI, r = sqrtf(rnd(i + 500)) * 178, x = 180 + cosf(a) * r, y = 180 + sinf(a) * r, m = rnd(i + 900); if(hypotf(x - EX, y - EY) < ER + 6) continue; gfxDot(x, y, 0.45f + m * m * 0.55f, i % 3 ? 0xDCE6FFu : 0xFFE2C4u, (uint8_t)((60 + 180 * m * m) * (1 - 0.45f * sstep(0.35f, 0.9f, (180 - y) / 180)))); }
    if(ready && still) earthDraw(feat.lon * DEG_TO_RAD, S);
    gfxLayerSave(k);
  }
  // girando: volta acelerada (4 min), com o Sol sempre de lado para aparecer o dia e um pedaco da noite
  if(ready && !still) { const float v = secs(240000) / 240 * TWO_PI, p = v + 1.15f + 0.45f * sinf(v), F[3] = {cosf(de) * sinf(v), sinf(de), cosf(de) * cosf(v)}; earthDraw(p, F); }
  hourDraw(HS_EARTH, n.t, n.valid);
}

// ================= Buraco negro =================
static uint8_t *disk = nullptr; static uint32_t *toneMap = nullptr;   // textura do disco 64 x 1024; cor por brilho e densidade
static const uint8_t *hmap = nullptr;
static bool holeInit()
{
  size_t len = 0; hmap = packFind("hole_map", &len); disk = (uint8_t *)artAlloc(64 * 1024); toneMap = (uint32_t *)artAlloc(64 * 64 * 4); if(!hmap || len < 100 || !disk || !toneMap) return false;
  for(int r = 0; r < 64; r++)
  {
    const float R = 2.55f + (r + 0.5f) * 3.75f / 64;
    for(int a = 0; a < 1024; a++) { const float w = a * TWO_PI / 1024; disk[r * 1024 + a] = 255 / 1.1f * (n2(sinf(w) * 2.2f + 5, R * 7, 1) * 0.5f + n2(cosf(w + R * 0.6f) * 3 + 9, R * 19, 2) * 0.35f + n2(sinf(w * 2 + R) * 2, R * 44, 3) * 0.25f); }
  }
  for(int q = 0; q < 64; q++) for(int i = 0; i < 64; i++)   // q: raiz do brilho; i: densidade
  {
    const float b = q / 63.0f * (q / 63.0f) * 4, al = i / 63.0f * 1.35f, m1 = constrain(b * 0.62f, 0.0f, 1.0f), m2 = constrain(b * 0.55f - 0.45f, 0.0f, 1.0f), k = al * b * 1.55f * 1.25f;
    const float c[3] = {1, (0.36f + 0.48f * m1) * (1 - m2) + 0.97f * m2, (0.08f + 0.54f * m1) * (1 - m2) + 0.95f * m2}; uint32_t o = (uint32_t)(255 * constrain(al * 0.75f, 0.0f, 0.92f)) << 24;
    for(int j = 0; j < 3; j++) o |= (uint32_t)(255 * (1 - expf(-k * c[j]))) << (16 - 8 * j);
    toneMap[q * 64 + i] = o;
  }
  return true;
}
static void drawHole(const Now &n)
{
  if(!ready && !failed) { ready = holeInit(); failed = !ready; }
  const uint32_t k = gfxHash(3, "buraco");
  if(!gfxLayer(k)) { gfxPhoto("bg_hole", 0x05050Au, 0x0C0906u, 0x05050Au); gfxLayerSave(k); }
  if(ready)
  {
    int sh[64]; const uint32_t ms = millis();
    for(int r = 0; r < 64; r++) { const float om = 2.6f / powf(2.55f + (r + 0.5f) * 3.75f / 64, 1.5f) * 1.1f; const uint32_t per = (uint32_t)(TWO_PI / om * 1000); sh[r] = (int)((uint64_t)(ms % per) * 1024 / per); }
    const uint8_t *seg[2]; seg[0] = hmap; seg[1] = hmap + 8 + ((const uint32_t *)hmap)[1]; uint16_t *buf = fb();
    for(int l = 1; l >= 0; l--)   // primeiro a parte de tras do disco, depois a da frente
    {
      const uint32_t runs = ((const uint32_t *)seg[l])[0]; const uint8_t *p = seg[l] + 8;
      for(uint32_t s = 0; s < runs; s++)
      {
        const uint16_t *h = (const uint16_t *)p; const int y = h[0], x = h[1], c = h[2]; const uint32_t *d = (const uint32_t *)(p + 8); p += 8 + c * 4; uint16_t *o = buf + y * LCD_W + x;
        for(int i = 0; i < c; i++)
        {
          const uint32_t v = d[i]; const int r = v >> 10 & 63, den = (int)(v >> 22) * (47 + disk[r << 10 | ((v + sh[r]) & 1023)] * 190 / 200) >> 12;   // densidade 0..63
          const uint32_t t = toneMap[(v >> 16 & 63) << 6 | min(63, den)]; const int tr = 256 - (t >> 24); const uint16_t w = __builtin_bswap16(o[i]);
          const int R = (((w >> 11) << 3) * tr >> 8) + (t >> 16 & 255), G = (((w >> 5 & 63) << 2) * tr >> 8) + (t >> 8 & 255), B = (((w & 31) << 3) * tr >> 8) + (t & 255);
          o[i] = gfxPack(min(255, R), min(255, G), min(255, B), x + i, y);
        }
      }
    }
  }
  hourDraw(HS_HOLE, n.t, n.valid);
}

// ================= Aurora =================
static const int AW = 181, AH = 118, WL = 234;   // metade do tamanho; linha da agua
static uint32_t *aur = nullptr; static const uint8_t *ridge = nullptr;
struct AurTab { uint8_t R1[3][512], R2[3][512]; float P[3][160][3]; struct Col { float b, w, a; } C[3][AW]; }; static AurTab *aut = nullptr;   // na PSRAM: a memoria interna e do Wi-Fi
static bool auroraInit()
{
  aur = (uint32_t *)artAlloc(AW * (AH + 1) * 4); aut = (AurTab *)artAlloc(sizeof(AurTab)); size_t len = 0; const uint8_t *r = packFind("aurora_ridge", &len); if(!aur || !aut || !r || len != LCD_W) return false;
  ridge = r;
  auto &P = aut->P;
  for(int k = 0; k < 3; k++) for(int i = 0; i < 160; i++)
  {
    const float h = (i - 4) / 90.0f, e = sstep(-0.035f, 0.02f, h) * expf(-max(h, 0.0f) * (3.6f + k * 1.2f)) * (1 - k * 0.18f) * 0.95f * 255, m = sstep(0.2f, 0.5f, h), q = sstep(0.02f, 0.38f, h);
    const float up[3] = {0.15f + 0.57f * m, 0.55f - 0.35f * m, 0.75f}, lo[3] = {0.16f, 1, 0.48f}; for(int c = 0; c < 3; c++) P[k][i][c] = e * (lo[c] + (up[c] - lo[c]) * q);
  }
  return true;
}
static void auroraDraw(float T)
{
  auto &R1 = aut->R1; auto &R2 = aut->R2; auto &P = aut->P; auto &C = aut->C;
  for(int k = 0; k < 3; k++) for(int i = 0; i < 512; i++) { R1[k][i] = 255 * powf(n2(i / 8.0f, T * 0.35f, 11 + k), 1.4f); R2[k][i] = 255 * n2(i / 4.0f, T * 0.8f, 21 + k); }
  for(int k = 0; k < 3; k++) for(int i = 0; i < AW; i++)
  {
    const float x = (i * 2 - 180) / 180.0f;
    C[k][i].b = 0.30f + k * 0.17f + 0.17f * sinf(x * (1.9f + k * 0.5f) + T * 0.11f * (1 + k * 0.3f) + k * 2.1f) + 0.26f * (n2(x * 2.2f + k * 9, T * 0.09f, 31 + k) - 0.5f);
    C[k][i].w = x * (1 + 0.2f * k) + 0.12f * sinf(T * 0.13f + x * 3 + k); C[k][i].a = 0.55f + 0.6f * n1(x * 1.4f - T * 0.10f + k * 4, 41 + k);
  }
  for(int j = 0; j <= AH; j++)
  {
    const float y = (j + 0.5f) / 90; uint32_t *o = aur + j * AW; const int hw = gfxRoundHalfWidth(max(0, WL - 1 - j * 2)) / 2 + 3;
    for(int i = 0; i < AW; i++)
    {
      if(abs(i - 90) > hw) { o[i] = 0; continue; }
      float r = 0, g = 0, b = 0;
      for(int k = 0; k < 3; k++)
      {
        const float h = y - C[k][i].b; const int hi = (int)(h * 90 + 4); if(hi < 0 || hi >= 160) continue;
        const float w = C[k][i].w + h * 0.10f; const float I = C[k][i].a * (0.35f + R1[k][(int)((w * 15 + 32) * 8) & 511] * (0.65f / 255) + R2[k][(int)((w * 42 + 64) * 4) & 511] * (0.35f / 255)); const float *p = P[k][hi]; r += p[0] * I; g += p[1] * I; b += p[2] * I;
      }
      o[i] = (uint32_t)min(255.0f, r) << 20 | (uint32_t)min(255.0f, g) << 10 | (uint32_t)min(255.0f, b);
    }
  }
  uint16_t *buf = fb(); const uint32_t MK = 0x0FF3FCFFu;
  auto row = [&](int y, float sy, int k, int sh) {   // soma uma linha: sy = linhas acima da agua; k = forca (256 = toda)
    const float f = max(0.0f, sy / 2 - 0.5f); const int j = min(AH - 1, (int)f), top = WL - (int)sy, hw = gfxRoundHalfWidth(y) + 1; const bool two = f - j >= 0.25f && f - j < 0.75f, up = f - j >= 0.75f;
    const uint32_t *a = aur + (j + up) * AW, *b = two ? a + AW : a; uint16_t *d = buf + y * LCD_W;
    for(int x = max(0, CX - hw); x < min(LCD_W, CX + hw); x++)
    {
      const int X = constrain(x + sh, 0, LCD_W - 1); if(top > ridge[X]) continue; const int i = X >> 1;
      uint32_t v = ((a[i] + b[i]) >> 1) & MK; if(X & 1) v = ((v + (((a[i + 1] + b[i + 1]) >> 1) & MK)) >> 1) & MK; if(!v) continue;
      const int r = v >> 20, g = v >> 10 & 255, bl = v & 255;
      if(k == 256) addPx(d[x], r, g, bl, DITH(x, y)); else addPx(d[x], r * k >> 8, g * k >> 8, bl * k >> 8, DITH(x, y));
    }
  };
  for(int y = 0; y < 206; y++) row(y, WL - y, 256, 0);
  for(int y = WL; y < LCD_H; y++) { const float d = (y - WL) / 180.0f; row(y, (y - WL) * 1.12f, 256 * 0.62f * (1 - 0.6f * sstep(0, 0.8f, d)), lroundf((n1(y / 3.0f - T * 0.5f, 5) - 0.5f) * 16 * (0.2f + d * 2))); }
}
static void drawAurora(const Now &n)
{
  if(!ready && !failed) { ready = auroraInit(); failed = !ready; }
  const uint32_t k = gfxHash(3, "aurora");
  if(!gfxLayer(k)) { gfxPhoto("bg_aurora2", 0x050812u, 0x0A1C24u, 0x03080Cu); gfxLayerSave(k); }
  if(ready) auroraDraw(secs(3600000));
  const bool rim = hourOnRim(); if(!rim) hourDraw(HS_AURORA, n.t, n.valid);
  char b[48]; shortDate(b, sizeof(b), n, 176, FxR15); gfxTextShadowFit(b, CX, hourSubY(327, n.t), 186, FxR15, 0xC4DCD8u);
  if(rim) hourDraw(HS_AURORA, n.t, n.valid);
}

// ================= Fogueira =================
static const int FN = 32, FW = 90, FH = 100, GW = 122, GH = 126, GX = 60, GY = 58;   // chama: quadros de 90 x 100; area da luz em meia resolucao
static uint8_t *fire = nullptr, *heat = nullptr; static uint32_t *lum = nullptr;
static bool fireInit()
{
  fire = artGray("fire_sheet", 720, 400); lum = (uint32_t *)artAlloc((GW + 1) * (GH + 1) * 4); heat = (uint8_t *)artAlloc(GW * GH); if(!fire || !lum || !heat) return false;
  memset(lum, 0, (GW + 1) * (GH + 1) * 4);
  for(int y = 0; y < GH; y++) for(int x = 0; x < GW; x++) { const float dx = (GX + x * 2 - 180) / 118.0f, dy = (GY + y * 2 - 222) / 120.0f, q = max(0.0f, 1 - sqrtf(dx * dx + dy * dy)); heat[y * GW + x] = (uint8_t)(255 * q * q); }
  return true;
}
static void fireDraw(uint32_t ms)
{
  static uint32_t pal[256]; static bool tab = false;
  if(!tab) { tab = true; for(int i = 0; i < 256; i++) { const float I = i / 255.0f * 1.35f, k = 1.3f * 0.95f; pal[i] = i < 5 ? 0 : (uint32_t)(255 * (1 - expf(-k * 1.55f * powf(I, 0.85f)))) << 20 | (uint32_t)(255 * (1 - expf(-k * 0.92f * powf(I, 1.9f)))) << 10 | (uint32_t)(255 * (1 - expf(-k * 0.34f * powf(I, 5)))); } }
  const uint32_t MK = 0x0FF3FCFFu, q = ms % 3000 * FN; const int f0 = q / 3000, f1 = (f0 + 1) % FN, w1 = (q % 3000) * 256 / 3000, w0 = 256 - w1, fk = (int)(30 * n1((ms % 600000) / 1000.0f * 4, 3));   // tremor da luz
  const uint8_t *A = fire + f0 / 8 * FH * 720 + f0 % 8 * FW, *B = fire + f1 / 8 * FH * 720 + f1 % 8 * FW;
  for(int y = 0; y < GH; y++)
  {
    uint32_t *o = lum + y * (GW + 1); const uint8_t *h = heat + y * GW;
    for(int x = 0; x < GW; x++)
    {
      const int e = h[x] * fk >> 8; uint32_t v = (uint32_t)e << 20 | (uint32_t)(e * 90 >> 8) << 10 | (e * 22 >> 8);
      const int fx = x - 15; if((unsigned)fx < (unsigned)FW && y < FH) { const uint32_t p = pal[(A[y * 720 + fx] * w0 + B[y * 720 + fx] * w1) >> 8]; if(p) { const int r = (v >> 20) + (p >> 20), g = (v >> 10 & 255) + (p >> 10 & 255), b = (v & 255) + (p & 255); v = (uint32_t)min(255, r) << 20 | (uint32_t)min(255, g) << 10 | (uint32_t)min(255, b); } }
      o[x] = v;
    }
  }
  uint16_t *buf = fb();
  for(int y = 0; y < GH * 2 - 1; y++)
  {
    const uint32_t *a = lum + (y >> 1) * (GW + 1), *b = y & 1 ? a + GW + 1 : a; uint16_t *d = buf + (GY + y) * LCD_W + GX;
    for(int x = 0; x < GW * 2 - 2; x++)
    {
      const int i = x >> 1; uint32_t v = ((a[i] + b[i]) >> 1) & MK; if(x & 1) v = ((v + (((a[i + 1] + b[i + 1]) >> 1) & MK)) >> 1) & MK; if(!v) continue;
      screenPx(d[x], v >> 20, v >> 10 & 255, v & 255, DITH(x, y));
    }
  }
}
static void flags(float t, float light)
{
  static const uint32_t COL[5] = {0xB8452Fu, 0xC08A2Cu, 0x2F6F8Fu, 0x8A3F76u, 0x4D7F47u}; uint16_t *buf = fb();
  for(int r = 0; r < 2; r++)
  {
    const float y0 = r ? 70 : 36, sg = r ? 24 : 30, br = 1 + 0.03f * sinf(t * 0.9f + r); auto Y = [&](float x) { const float q = (x - 180) / 180; return y0 + sg * (1 - q * q) * br; };
    for(int x = 0; x < LCD_W; x += 8) gfxBlendLine(x, Y(x), x + 8, Y(x + 8), 0xBE966Eu, 140);
    for(int i = 0; i < 15; i++)
    {
      const float x = 12 + i * 24 + r * 9, y = Y(x), w = 8.5f - r, h = 20 - r * 2, b = sinf(t * 1.7f + i * 1.3f + r) * 2.4f, sl = 2 * (180 - x) / 180 * sg / 180, sk = b * 0.06f; const uint32_t c = COL[(i * 2 + r * 3) % 5];
      for(int py = max(0, (int)(y - 5)); py < y + h + 5; py++) for(int px = max(0, (int)(x - w - 4)); px <= min(LCD_W - 1, (int)(x + w + 5)); px++)
      {
        const float dx = px + 0.5f - x, dy = py + 0.5f - y, u = dx - sk * dy, v = dy - sl * u, cov = constrain(w - fabsf(u - b * 0.4f * v / h) + 0.5f, 0.0f, 1.0f) * constrain(v + 0.5f, 0.0f, 1.0f) * constrain(h - 6 * (1 - min(1.0f, fabsf(u) / w)) - v + 0.5f, 0.0f, 1.0f); if(cov <= 0.02f) continue;
        const float k = 0.28f + (0.10f + 0.22f * light) * constrain(v / h, 0.0f, 1.0f) + 0.05f * sinf(u * 0.5f + b); const int R = (c >> 16) * k + 8, G = (c >> 8 & 255) * k + 4, B = (c & 255) * k + 5; uint16_t &p = buf[py * LCD_W + px]; p = gfxBlend(p, (uint32_t)R << 16 | G << 8 | B, (uint8_t)(cov * 255));
      }
    }
  }
}
static void drawFire(const Now &n)
{
  if(!ready && !failed) { ready = fireInit(); failed = !ready; }
  const uint32_t ms = millis(), k = gfxHash(3, "fogueira"); const float t = (ms % 3600000) / 1000.0f;
  if(!gfxLayer(k)) { gfxPhoto("bg_fire", 0x05050Au, 0x3A1808u, 0x140803u); gfxLayerSave(k); }
  if(ready) fireDraw(ms);
  flags(t, 0.8f + 0.2f * sinf(t * 9) * sinf(t * 5.3f));
  uint16_t *buf = fb();
  for(int i = 0; i < 34; i++)   // fagulhas
  {
    const uint32_t P = 2600 + (uint32_t)(rnd(i) * 2400), tt = ms + (uint32_t)(rnd(i + 9) * P), q = tt / P * 7 + i * 101; const float a = (tt % P) / (float)P;
    const float x = 180 + (rnd(q) - 0.5f) * 90 + sinf(a * 7 + q % 7) * 12 * a + (rnd(q + 1) - 0.5f) * 110 * a, y = 212 - a * (130 + rnd(q + 2) * 80), s = 0.8f + rnd(q + 3) * 0.9f; const int A = (1 - a) * 255;
    for(int yy = (int)(y - s); yy <= (int)(y + s); yy++) for(int xx = (int)(x - s); xx <= (int)(x + s); xx++)
    { const float c = constrain(s + 0.5f - hypotf(xx + 0.5f - x, yy + 0.5f - y), 0.0f, 1.0f); if(c > 0 && (unsigned)xx < LCD_W && (unsigned)yy < LCD_H) { const int m = c * A; addPx(buf[yy * LCD_W + xx], m, (int)(190 - a * 110) * m >> 8, (int)(90 - a * 70) * m >> 8, 0); } }
  }
  const bool rim = hourOnRim(); if(!rim) hourDraw(HS_FIRE, n.t, n.valid);
  char b[24]; if(!netConnected()) strlcpy(b, T("No network","Sem rede","Sin red"), sizeof(b)); else if(n.wx) snprintf(b, sizeof(b), "%d°", uT(n.w.temp)); else b[0] = 0;
  if(b[0]) gfxTextShadow(b, CX + 2, hourSubY(335, n.t), FontSmall, 0xFFD9B3u);
  if(rim) hourDraw(HS_FIRE, n.t, n.valid);
}

// ================= Valvulas Nixie =================
static uint16_t *nix = nullptr; static uint32_t minAt = 0; static int lastMin = -1, prevMin = -1;   // para animar a troca do minuto
static void minuteTick(const Now &n) { const int m = n.valid ? n.t.tm_hour * 60 + n.t.tm_min : -1; if(m != lastMin) { prevMin = lastMin < 0 ? m : lastMin; lastMin = m; minAt = millis(); } }
static bool nixInit()
{
  nix = (uint16_t *)artAlloc(560 * 136 * 2); if(!nix) return false;
  return jpgEach("nixie_sheet", 560, 136, [](void *, int x, int y, const uint8_t *c) { nix[y * 560 + x] = c[0] < 10 ? 0 : (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3; }, nullptr);
}
static void nixDigit(int x0, int c, int k)
{
  uint16_t *buf = fb();
  for(int y = 0; y < 136; y++) { const uint16_t *s = nix + y * 560 + c * 56; uint16_t *d = buf + (104 + y) * LCD_W + x0 - 28; for(int x = 0; x < 56; x++) if(s[x]) screenPx(d[x], (s[x] >> 11 << 3) * k >> 8, (s[x] >> 5 & 63) * 4 * k >> 8, (s[x] & 31) * 8 * k >> 8, 0); }
}
static void drawNixie(const Now &n)
{
  static const int16_t X[4] = {62, 132, 228, 298}; if(!ready && !failed) { ready = nixInit(); failed = !ready; }
  minuteTick(n); const uint32_t ms = millis(); char b[48], d2[40]; b[0] = 0;
  static const char *const D[3][7] = {{"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"},{"domingo","segunda","terça","quarta","quinta","sexta","sábado"},{"domingo","lunes","martes","miércoles","jueves","viernes","sábado"}};
  if(n.wx) snprintf(b, sizeof(b), "%d°   %d%%", uT(n.w.temp), n.w.hum);
  if(!netConnected()) strlcpy(d2, T("No network","Sem rede","Sin red"), sizeof(d2)); else if(n.valid) snprintf(d2, sizeof(d2), "%s, %d", D[uiLang][n.t.tm_wday], n.t.tm_mday); else strlcpy(d2, T("Waiting for time…","Aguardando a hora…","Esperando la hora…"), sizeof(d2));
  const uint32_t k = gfxHash(gfxHash(gfxHash(3, "nixie"), b), d2);
  if(!gfxLayer(k)) { gfxPhoto("bg_nixie", 0x141210u, 0x1E1814u, 0x130B07u); gfxTextFit(d2, CX, 58, 200, FontSmall, 0xC9A88Bu); if(b[0]) gfxText(b, CX, 303, FontBody, 0xECCFB4u); gfxLayerSave(k); }
  if(!n.valid) return;
  if(!ready) { snprintf(b, sizeof(b), "%02d:%02d", n.t.tm_hour, n.t.tm_min); gfxText(b, CX, 172, FxClockL, 0xFFB46Eu); return; }
  const int dg[4] = {n.t.tm_hour / 10, n.t.tm_hour % 10, n.t.tm_min / 10, n.t.tm_min % 10}, pv[4] = {prevMin / 600, prevMin / 60 % 10, prevMin % 60 / 10, prevMin % 10}; const float t = (ms % 3600000) / 1000.0f;
  for(int i = 0; i < 4; i++)
  {
    int c = dg[i]; float A = 0.93f + 0.07f * sinf(t * 37 + i * 9) * sinf(t * 11 + i); const uint32_t e = ms - minAt;
    if(dg[i] != pv[i] && e < 525) { c = (pv[i] + e / 50) % 10; A = 0.75f; }
    const int cy = (int)(ms % 20000) - 17000 - i * 180; if(cy > 0 && cy < 1300) { c = (dg[i] + cy / 130) % 10; A = 0.85f; }   // rodizio dos catodos, como nas valvulas de verdade
    nixDigit(X[i], c, (int)(A * 256));
  }
  const int on = ms % 1000 < 500 ? 255 : 64; for(int y : {152, 196}) { gfxGlow(180, y, 16, 0xFF6A1Cu, on * 3 / 5); gfxDot(180, y, 2.6f, 0xFFB468u, on); gfxDot(180, y, 1.2f, 0xFFE8C8u, on); }
}

// ================= Palhetas =================
static uint8_t *pal = nullptr; static const int PW = 680;
static uint32_t flapAt = 0; static int flapSet = 0, flapPrev = -1; static char flapRow[2][2][13 * 3];   // [conjunto anterior / atual][linha]
static bool flapBusy = false;
static int flapIdx(const char *&p)   // proximo caractere (UTF-8) -> posicao na folha
{
  const uint8_t c = *p++; if(c < 0x80)
  {
    if(c >= 'A' && c <= 'Z') return 1 + c - 'A'; if(c >= 'a' && c <= 'z') return 1 + c - 'a'; if(c >= '0' && c <= '9') return 27 + c - '0';
    switch(c) { case '/': return 37; case '%': return 38; case '-': return 40; case '.': return 41; case ',': return 42; default: return 0; }
  }
  const uint8_t d = *p; if(d) p++;
  if(c == 0xC2) return d == 0xB0 ? 39 : 0;
  if(c != 0xC3) { while((*p & 0xC0) == 0x80) p++; return 0; }
  switch(d & 0xDF) { case 0x83: return 43; case 0x87: return 44; case 0x89: return 45; case 0x8D: return 46; case 0x80: case 0x81: case 0x82: case 0x84: return 1; case 0x88: case 0x8A: return 5; case 0x91: return 14; case 0x93: case 0x94: case 0x95: return 15; case 0x9A: case 0x9C: return 21; default: return 0; }
}
struct Card { int w, h, sx, sy, pitch, line, perRow; };
static const Card CD[4] = {{64, 98, 2, 2, 68, 0, 10}, {25, 37, 2, 105, 29, 0, 10}, {18, 29, 2, 149, 22, 34, 24}, {16, 26, 2, 217, 20, 31, 24}};
static void flapCard(const Card &q, int x, int y, int a, int b, float u)   // a = o que estava, b = o que entra, u = 0..1
{
  uint16_t *buf = fb(); auto src = [&](int c) { return pal + (q.sy + c / q.perRow * q.line) * PW + q.sx + c % q.perRow * q.pitch; }; const uint8_t *A = src(a), *B = src(b);
  if(a != b && u < 1) flapBusy = true; else u = 1;
  const float half = q.h / 2.0f, k = u < 1 ? max(0.02f, fabsf(cosf(u * PI))) : 1;
  for(int j = -2; j < q.h + 2; j++)
  {
    if((unsigned)(y + j) >= LCD_H) continue;
    const uint8_t *s; int sh = 256;
    if(j < 0 || j >= q.h) s = B + j * PW;
    else if(u >= 1) s = B + j * PW;
    else
    {
      const float d = j + 0.5f - half; s = d < 0 ? B + j * PW : A + j * PW; sh = d < 0 ? 256 * (1 - 0.45f * (1 - u)) : u > 0.5f ? 256 * (1 - 2 * (u - 0.5f) * (1 - u)) : 256;
      if(u < 0.5f && d < 0 && -d < half * k) { s = A + (int)(half + d / k) * PW; sh = 256 * (1 - 1.1f * u); }
      if(u >= 0.5f && d > 0 && d < half * k) { s = B + min(q.h - 1, (int)(half + d / k)) * PW; sh = 256 * (1 - 1.2f * (1 - u)); }
    }
    uint16_t *o = buf + (y + j) * LCD_W + x;
    for(int i = -2; i < q.w + 2; i++) if((unsigned)(x + i) < LCD_W) { const int v = s[i] * sh >> 8; o[i] = gfxPack(v, v, v > 90 ? v - ((v - 90) >> 4) : v, x + i, y + j); }
  }
}
static bool flapText(int set, char *a, char *b, size_t n, const Now &w)   // conteudo de verdade: voo mais perto, temperatura, chuva, vento, umidade
{
  char u[24];
  switch(set)
  {
    case 0: return flightsNearest(a, n, b, n);
    case 1: if(!w.wx) return false; strlcpy(a, T("TEMPERATURE","TEMPERATURA","TEMPERATURA"), n); snprintf(b, n, "%d %s", uT(w.w.temp), uTsym()); return true;
    case 2: if(!w.wx) return false; strlcpy(a, T("RAIN","CHUVA","LLUVIA"), n); snprintf(b, n, "%d %%", w.w.rainProb); return true;
    case 3: if(!w.wx) return false; strlcpy(a, T("WIND","VENTO","VIENTO"), n); uWind(u, sizeof(u), w.w.wind); strlcpy(b, u, n); return true;
    case 4: if(!w.wx) return false; strlcpy(a, T("HUMIDITY","UMIDADE","HUMEDAD"), n); snprintf(b, n, "%d %%", w.w.hum); return true;
  }
  return false;
}
static void flapRowDraw(int j, const Card &q, int y, uint32_t e)
{
  const int N = 12; int ch[2][N]; memset(ch, 0, sizeof(ch));
  for(int k = 0; k < 2; k++) { int tmp[N], m = 0; const char *p = flapRow[k][j]; while(*p && m < N) tmp[m++] = flapIdx(p); const int o = (N - m) / 2; for(int i = 0; i < m; i++) ch[k][o + i] = tmp[i]; }
  const int x0 = 180 - N * (q.w + 2) / 2 + 1, ST = 7;
  for(int i = 0; i < N; i++)
  {
    const int a = ch[0][i], b = ch[1][i]; const float st = ((int)e - i * 50 - j * 200) / 85.0f; int p = b, o = b; float u = 1;
    if(a != b && st < ST) { const int f = max(0, (int)st); auto L = [&](int m) { return m <= 0 ? a : m >= ST ? b : (int)(hsh(i * 7 + m * 31 + flapSet * 101 + j) % 37); }; o = L(f); p = L(f + 1); u = st < 0 ? 0 : st - f; if(o == p) flapBusy = true; }
    flapCard(q, x0 + i * (q.w + 2), y, o, p, u);
  }
}
static void drawFlap(const Now &n)
{
  if(!ready && !failed) { pal = artGray("flap_sheet", PW, 276); ready = pal; failed = !ready; flapPrev = -1; }
  minuteTick(n); const uint32_t ms = millis(); char b[48]; flapBusy = false;
  static const char *const M[3][12] = {{"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"},{"jan","fev","mar","abr","mai","jun","jul","ago","set","out","nov","dez"},{"ene","feb","mar","abr","may","jun","jul","ago","sep","oct","nov","dic"}};
  if(!netConnected()) strlcpy(b, T("No network","Sem rede","Sin red"), sizeof(b)); else if(!n.valid) strlcpy(b, T("Waiting for time…","Aguardando a hora…","Esperando la hora…"), sizeof(b));
  else if(uiLang == LANG_EN) snprintf(b, sizeof(b), "%s, %s %d", WD[0][n.t.tm_wday], M[0][n.t.tm_mon], n.t.tm_mday); else snprintf(b, sizeof(b), "%s %d %s", WD[uiLang][n.t.tm_wday], n.t.tm_mday, M[uiLang][n.t.tm_mon]);
  const uint32_t k = gfxHash(gfxHash(3, "palhetas"), b);
  if(!gfxLayer(k)) { uint16_t *buf = fb(); for(int y = 0; y < LCD_H; y++) { const float q = y < 180 ? y / 180.0f : (y - 180) / 180.0f; const int v = y < 180 ? 37 - 15 * q : 22 + 6 * q; for(int x = 0; x < LCD_W; x++) buf[y * LCD_W + x] = gfxPack(v - 1, v, v + 2, x, y); } gfxTextFit(b, CX, 312, 190, FontSmall, 0xAEB2B5u); gfxLayerSave(k); }
  const int h = n.t.tm_hour, m = n.t.tm_min, s = n.t.tm_sec;
  if(!ready) { snprintf(b, sizeof(b), "%02d:%02d", h, m); if(n.valid) gfxText(b, CX, 153, FxClockL, 0xF1EFE8u); return; }
  if(n.valid)
  {
    static const int16_t X[4] = {41, 109, 187, 255}; const int c[4] = {h / 10, h % 10, m / 10, m % 10}, p[4] = {prevMin / 600, prevMin / 60 % 10, prevMin % 60 / 10, prevMin % 10};
    for(int i = 0; i < 4; i++) flapCard(CD[0], X[i], 104, p[i], c[i], constrain((ms - minAt) / 420.0f - i * 0.167f, 0.0f, 1.0f));
    if(cfg.showSeconds) { const int q = (s + 59) % 60; const float u = min(1.0f, (hourSecond(n.t) - s) / 0.32f); flapCard(CD[1], 154, 56, q / 10, s / 10, u); flapCard(CD[1], 181, 56, q % 10, s % 10, u); }
  }
  // troca o texto a cada 7 s (na primeira vez as palhetas partem do vazio)
  if(flapPrev < 0) { memset(flapRow, 0, sizeof(flapRow)); flapSet = 4; flapPrev = 0; flapAt = ms - 7000; }
  if(ms - flapAt >= 7000)
  {
    char a[40], c[40]; bool ok = false; for(int i = 0; i < 5 && !ok; i++) { flapSet = (flapSet + 1) % 5; a[0] = c[0] = 0; ok = flapText(flapSet, a, c, sizeof(a), n); }
    memcpy(flapRow[0], flapRow[1], sizeof(flapRow[0])); if(ok) { strlcpy(flapRow[1][0], a, sizeof(flapRow[1][0])); strlcpy(flapRow[1][1], c, sizeof(flapRow[1][1])); } flapAt = ms;
  }
  flapRowDraw(0, CD[2], 222, ms - flapAt); flapRowDraw(1, CD[3], 260, ms - flapAt);
}

// ================= Engrenagens =================
static uint32_t *gear = nullptr; static uint8_t *gshade = nullptr; static const int GSW = 428;
static bool gearInit()
{
  gear = (uint32_t *)artAlloc(GSW * 146 * 4); gshade = (uint8_t *)artAlloc(GSW * 146); if(!gear || !gshade) return false;
  const bool ok = jpgEach("gears_sheet", GSW, 438, [](void *, int x, int y, const uint8_t *c) {   // desenho, recorte e brilho, um embaixo do outro
    const int i = y % 146 * GSW + x, v = c[1]; if(y < 146) gear[i] = (uint32_t)c[0] << 16 | (uint32_t)c[1] << 8 | c[2]; else if(y < 292) gear[i] = (gear[i] & 0xFFFFFF) | (uint32_t)(v < 12 ? 0 : v > 244 ? 255 : v) << 24; else gshade[i] = v; }, nullptr);
  if(ok) for(int i = 0; i < GSW * 146; i++) { const uint32_t g = gear[i], al = g >> 24; gear[i] = al << 24 | ((g >> 16 & 255) * al / 255) << 16 | ((g >> 8 & 255) * al / 255) << 8 | (g & 255) * al / 255; }   // cor ja multiplicada pelo recorte
  return ok;
}
static void gearDraw(int X, int w, float cx, float cy, float an)   // o desenho gira; o brilho do metal fica parado, como a luz
{
  uint16_t *buf = fb(); const float c = cosf(an), s = sinf(an), h = w / 2.0f; const int px0 = (int)floorf(cx - h), py0 = (int)floorf(cy - h); const int32_t dc = c * 65536, ds = s * 65536;
  for(int j = 0; j < w; j++)
  {
    const float dy = py0 + j + 0.5f - cy, dx = px0 + 0.5f - cx; int32_t u = (int32_t)((dx * c + dy * s + h - 0.5f) * 65536), v = (int32_t)((-dx * s + dy * c + h - 0.5f) * 65536); uint16_t *d = buf + (py0 + j) * LCD_W + px0; const uint8_t *sh = gshade + j * GSW + X;
    for(int i = 0; i < w; i++, u += dc, v -= ds)
    {
      const int iu = u >> 16, iv = v >> 16; if((unsigned)iu >= (unsigned)w - 1 || (unsigned)iv >= (unsigned)w - 1) continue;
      const uint32_t *t = gear + iv * GSW + X + iu, a = t[0], b = t[1], e = t[GSW], f = t[GSW + 1]; if(!((a | b | e | f) >> 24)) continue;
      const uint32_t fu = u >> 11 & 31, fv = v >> 11 & 31, w11 = fu * fv >> 2, w10 = (fu << 3) - w11, w01 = (fv << 3) - w11, w00 = 256 - w10 - w01 - w11, M = 0x00FF00FFu;
      const uint32_t rb = ((a & M) * w00 + (b & M) * w10 + (e & M) * w01 + (f & M) * w11) >> 8 & M, ag = ((a >> 8 & M) * w00 + (b >> 8 & M) * w10 + (e >> 8 & M) * w01 + (f >> 8 & M) * w11) >> 8 & M;
      const int al = ag >> 16, k = sh[i]; if(al < 3) continue; int R = rb >> 16, G = ag & 255, B = rb & 255;
      if(k > 128) { const int q = (k - 128) * 2; R += (al - R) * q >> 8; G += (al - G) * q >> 8; B += (al - B) * q >> 8; } else { R = R * k >> 7; G = G * k >> 7; B = B * k >> 7; }
      const uint16_t o = __builtin_bswap16(d[i]); const int na = 256 - al - (al >> 7); d[i] = gfxPack(R + (((o >> 11) << 3) * na >> 8), G + (((o >> 5 & 63) << 2) * na >> 8), B + (((o & 31) << 3) * na >> 8), px0 + i, py0 + j);
    }
  }
}
static void ruby(float x, float y, float r) { gfxDot(x, y, r + 1, 0x2A0E08u, 150); gfxDot(x, y, r, 0x7C1420u); gfxDot(x - r * 0.27f, y - r * 0.32f, r * 0.27f, 0xFFBEBEu, 190); }
static void steelHand(float deg, float L, float w)
{
  const float a = deg * DEG_TO_RAD, ux = sinf(a), uy = -cosf(a), vx = -uy, vy = ux; auto P = [&](float *q, float l, float o, float sx, float sy) { q[0] = CX + ux * l + vx * o + sx; q[1] = CY + uy * l + vy * o + sy; };
  auto shape = [&](float e, float sx, float sy, uint32_t c, uint8_t al, int side) {
    float p[5][2]; const float h = w / 2 + e, l = side == 1 ? -h : side == 2 ? 0 : -h, r = side == 1 ? 0 : h; int n = 0;
    P(p[n++], -22 - e, l, sx, sy); if(side != 2) P(p[n++], L * 0.7f, l, sx, sy); P(p[n++], L + e * 1.6f, 0, sx, sy); if(side != 1) P(p[n++], L * 0.7f, r, sx, sy); P(p[n++], -22 - e, r, sx, sy); gfxPoly(p, n, c, al);
  };
  for(int k = 0; k < 3; k++) shape(2.4f - k * 1.2f, 2, 4, 0x000000u, 58, 0);
  shape(0.9f, 0, 0, 0x0E121Cu, 235, 0); shape(-0.4f, 0, 0, 0x8D959Fu, 255, 2); shape(-0.4f, 0, 0, 0xFBFCFDu, 255, 1);
}
static void drawGears(const Now &n)
{
  if(!ready && !failed) { ready = gearInit(); failed = !ready; }
  const float s = n.valid ? hourSecond(n.t) : secs(60000), tk = floorf(s * 5) / 5, a = tk * 6 * DEG_TO_RAD, m = n.t.tm_min + tk / 60, h = n.t.tm_hour % 12 + m / 60;   // 5 batidas por segundo
  const uint32_t k = gfxHash(gfxHash(3, "engrenagens"), ready ? n.t.tm_min * 300 + (int)(tk * 5 + 0.5f) : -1);
  if(!gfxLayer(k))
  {
    gfxPhoto("gears_base", 0x3A3D42u, 0x24262Au, 0x17181Bu); const float M = n.t.tm_min * TWO_PI;
    if(ready) { gearDraw(0, 146, 112, 206, (a + M) / 3); gearDraw(146, 130, 206, 121, -fmodf((a + M) * 0.375f, TWO_PI) + 0.03f); gearDraw(276, 70, 101, 111, -fmodf((a + M) * 0.8f, TWO_PI)); gearDraw(346, 82, 263, 193, (a + M) * 2 / 3); }
    ruby(112, 206, 4.4f); ruby(206, 121, 4.4f); ruby(101, 111, 4.4f); ruby(263, 193, 4.4f); gfxLayerSave(k);
  }
  // balanco e mola: vao e voltam 1,25 vez por segundo
  const float bx = 214, by = 258, w = secs(800) / 0.8f * TWO_PI, ba = sinf(w) * 2.1f, br = 0.62f + 0.05f * sinf(w); float lx = 0, ly = 0;
  for(int i = 0; i <= 100; i++) { const float q = i * (TWO_PI * 5 / 100), r = 4 + q * br, g = q + ba * 0.5f * (1 - q / 31.5f), x = bx + cosf(g) * r, y = by + sinf(g) * r; if(i) gfxSeg(lx, ly, x, y, 0.45f, 0.45f, 0x5A78BEu, 240); lx = x; ly = y; }
  const float cb = cosf(ba), sb = sinf(ba); gfxSeg(bx - cb * 39, by - sb * 39 + 2, bx + cb * 39, by + sb * 39 + 2, 2.2f, 2.2f, 0x000000u, 90); gfxSeg(bx - cb * 39, by - sb * 39, bx + cb * 39, by + sb * 39, 2, 2, 0xC39C55u); gfxSeg(bx - cb * 39 + sb * 0.8f, by - sb * 39 - cb * 0.8f, bx + cb * 39 + sb * 0.8f, by + sb * 39 - cb * 0.8f, 0.5f, 0.5f, 0xF4DDA4u, 170);
  for(int i = 0; i < 10; i++) { const float q = ba + i * TWO_PI / 10 + 0.3f; gfxSeg(bx + cosf(q) * 44.5f, by + sinf(q) * 44.5f, bx + cosf(q) * 46.5f, by + sinf(q) * 46.5f, 1.9f, 1.9f, 0xE6C98Cu); }
  ruby(bx, by, 4);
  if(!n.valid) return;
  steelHand(h * 30, 94, 15); steelHand(m * 6, 140, 12);
  if(cfg.showSeconds) { float x0, y0, x1, y1; gfxPt(CX, CY, -36, tk * 6, x0, y0); gfxPt(CX, CY, 164, tk * 6, x1, y1); gfxSeg(x0 + 2, y0 + 5, x1 + 2, y1 + 5, 1.3f, 1.3f, 0x000000u, 90); gfxSeg(x0, y0, x1, y1, 0.8f, 0.8f, 0xB3242Cu); gfxPt(CX, CY, -30, tk * 6, x0, y0); gfxDot(x0, y0, 5, 0xB3242Cu); }
  gfxDot(CX, CY, 5, 0xD9DDE2u); gfxDot(CX, CY, 2, 0x555B62u);
}

// ================= Entrada =================
bool artIs(uint8_t s) { return s >= CLK_NEWYEAR && s <= CLK_GEARS; }
void artDraw(uint8_t style, const Now &n)
{
  const uint32_t ms = millis();
  if(style != cur) { artDrop(); cur = style; failed = false; lastMin = -1; }
  if(failed && !failAt) failAt = ms | 1;
  if(failed && ms - failAt > 15000) { artDrop(); failed = false; failAt = 0; }   // faltou memoria: tenta de novo daqui a pouco
  usedAt = ms;
  switch(style)
  {
    case CLK_NEWYEAR: drawNewYear(n); break;
    case CLK_EARTH: drawEarth(n); break;
    case CLK_HOLE: drawHole(n); break;
    case CLK_AURORA: drawAurora(n); break;
    case CLK_FIRE: drawFire(n); break;
    case CLK_NIXIE: drawNixie(n); break;
    case CLK_FLAP: drawFlap(n); break;
    case CLK_GEARS: drawGears(n); break;
  }
  if(!failed) failAt = 0;
}
uint32_t artFrameMs(uint8_t style)
{
  switch(style)
  {
    case CLK_NEWYEAR: return 50;
    case CLK_EARTH: return feat.hModel == HM_HANDS && cfg.showSeconds ? 200 : feat.earthMode == 1 ? 0 : 250;
    case CLK_HOLE: return 90;
    case CLK_AURORA: return 110;
    case CLK_FIRE: return 75;
    case CLK_NIXIE: return 80;
    case CLK_FLAP: return flapBusy ? 40 : 120;
    case CLK_GEARS: return 66;
    default: return 0;
  }
}
