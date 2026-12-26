#include "Clock.h"
#include "Lang.h"
#include "Gfx.h"
#include "Units.h"
#include "Config.h"
#include "Feat.h"
#include "Net.h"
#include "Sky.h"
#include "Weather.h"
#include "Pack.h"
#include "Moon.h"
#include "ClockArt.h"
#include "Crash.h"
#include "ClockHour.h"
#include <time.h>
#include <math.h>

static const char *const WEEKDAYS[3][7] = {
  {"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"},
  {"domingo","segunda-feira","terça-feira","quarta-feira","quinta-feira","sexta-feira","sábado"},
  {"domingo","lunes","martes","miércoles","jueves","viernes","sábado"}};
static const char *const WD3S[3][7] = {{"SUN","MON","TUE","WED","THU","FRI","SAT"},{"DOM","SEG","TER","QUA","QUI","SEX","SÁB"},{"DOM","LUN","MAR","MIÉ","JUE","VIE","SÁB"}};
#define WD3 WD3S[uiLang]
static const char *const wd3[3][7] = {
  {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"},
  {"dom","seg","ter","qua","qui","sex","sáb"},
  {"dom","lun","mar","mié","jue","vie","sáb"}};
static const char *const MONTHS[3][12] = {
  {"January","February","March","April","May","June","July","August","September","October","November","December"},
  {"janeiro","fevereiro","março","abril","maio","junho","julho","agosto","setembro","outubro","novembro","dezembro"},
  {"enero","febrero","marzo","abril","mayo","junio","julio","agosto","septiembre","octubre","noviembre","diciembre"}};
static const char *const MON3S[3][12] = {{"JAN","FEB","MAR","APR","MAY","JUN","JUL","AUG","SEP","OCT","NOV","DEC"},{"JAN","FEV","MAR","ABR","MAI","JUN","JUL","AGO","SET","OUT","NOV","DEZ"},{"ENE","FEB","MAR","ABR","MAY","JUN","JUL","AGO","SEP","OCT","NOV","DIC"}};
#define MON3 MON3S[uiLang]
static const char *const mon3[3][12] = {
  {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"},
  {"jan","fev","mar","abr","mai","jun","jul","ago","set","out","nov","dez"},
  {"ene","feb","mar","abr","may","jun","jul","ago","sep","oct","nov","dic"}};
static const char *const STYLE_NAMES[] = {"Céu", "Clássico", "Anel 24 h", "Minimal", "Cockpit", "Simples",
  "Art Déco", "Relógio de bolso", "Rádio valvulado", "Relógio de bordo", "Altímetro", "Horizonte artificial", "Bússola HSI", "Cronógrafo", "Natal",
  "Ano Novo", "Terra", "Buraco negro", "Aurora", "Fogueira", "Válvulas Nixie", "Palhetas", "Engrenagens"};

const char *clockStyleName(uint8_t s) { return s < CLK_COUNT ? STYLE_NAMES[s] : "?"; }

static uint32_t mixc(uint32_t a, uint32_t b, float t)
{
  t = constrain(t, 0.0f, 1.0f);
  const int r = ((a >> 16) & 255) + (((int)((b >> 16) & 255) - (int)((a >> 16) & 255)) * t);
  const int g = ((a >> 8) & 255) + (((int)((b >> 8) & 255) - (int)((a >> 8) & 255)) * t);
  const int bl = (a & 255) + (((int)(b & 255) - (int)(a & 255)) * t);
  return (r << 16) | (g << 8) | bl;
}
static uint32_t tempColor(float t)
{
  if(t < 22) return mixc(0x7FD8FFu, 0xFFC857u, (t - 12) / 10.0f);
  return mixc(0xFFC857u, 0xFF6B6Bu, (t - 22) / 12.0f);
}

static Now snap()
{
  Now n;
  const time_t now = time(nullptr);
  localtime_r(&now, &n.t);
  n.valid = netTimeValid();
  n.wx = weatherNow(&n.w);
  return n;
}

static void netBadge(int y, uint32_t col)
{
  if(netConnected()) return;
  gfxTextShadow(netApActive() ? T("Setup mode","Modo configuração","Modo configuración") : T("No network","Sem rede","Sin red"), CX, y, FontSmall, col);
}

static void longDate(char *b, size_t n, const Now &w)
{
  if(!w.valid) strlcpy(b, T("Waiting for time…","Aguardando a hora…","Esperando la hora…"), n);
  else if(uiLang == LANG_EN) snprintf(b, n, "%s, %s %d", WEEKDAYS[0][w.t.tm_wday], MONTHS[0][w.t.tm_mon], w.t.tm_mday);
  else snprintf(b, n, "%s, %d de %s", WEEKDAYS[uiLang][w.t.tm_wday], w.t.tm_mday, MONTHS[uiLang][w.t.tm_mon]);
}

static void shortDate(char *b, size_t n, const Now &w)
{
  if(uiLang == LANG_EN) snprintf(b, n, "%s, %s %d", wd3[0][w.t.tm_wday], MONTHS[0][w.t.tm_mon], w.t.tm_mday);
  else snprintf(b, n, "%s, %d de %s", wd3[uiLang][w.t.tm_wday], w.t.tm_mday, MONTHS[uiLang][w.t.tm_mon]);
}

// ---- Ceu: foto do tempo e da hora de agora ----
static void drawReal(const Now &n)
{
  skyDraw(true, SKY_CLOCK);
  char b[64];
  const int on = n.valid && cfg.showSeconds ? n.t.tm_sec : -1; const bool rim = n.valid && hourOnRim(), stack = feat.hModel == HM_STACK || feat.hModel == HM_OUTLINE;
  if(!rim) for(int i = 0; i < 60; i++) gfxTick(CX, CY, i % 5 ? 170 : 166, 175, i * 6, i % 5 ? 1.2f : 2.2f, 0xFFFFFFu, i <= on ? 240 : 88);
  if(netConnected()) longDate(b, sizeof(b), n);
  else strlcpy(b, netApActive() ? T("Setup mode","Modo configuração","Modo configuración") : T("No network","Sem rede","Sin red"), sizeof(b));
  const uint32_t dc = netConnected() ? 0xFFFFFFu : 0xFFD65Au;
  if(rim)
  {
    // ponteiros e anel ocupam a borda: data e temperatura vao para dentro, longe das marcas
    const bool ring = feat.hModel == HM_RING;
    if(netConnected() && n.valid)
    {
      if(ring) { if(uiLang == LANG_EN) snprintf(b, sizeof(b), "%s, %s %d", wd3[0][n.t.tm_wday], mon3[0][n.t.tm_mon], n.t.tm_mday); else snprintf(b, sizeof(b), "%s, %d %s", wd3[uiLang][n.t.tm_wday], n.t.tm_mday, mon3[uiLang][n.t.tm_mon]); }
      else shortDate(b, sizeof(b), n);
    }
    gfxTextShadowFit(b, CX, ring ? 170 : 112, ring ? 140 : 206, ring ? FxR15 : FontSmall, dc);
    if(n.wx) { char t1[40]; strlcpy(t1, weatherConditionShort(n.w.code), sizeof(t1)); snprintf(b, sizeof(b), "%d°  %s", uT(n.w.temp), t1); gfxTextShadowFit(b, CX, ring ? 194 : 250, ring ? 140 : 180, ring ? FxR15 : FontSmall, 0xFFFFFFu); }
    hourDraw(HS_SKY, n.t, true); return;
  }
  if(stack && netConnected() && n.valid && gfxTextWidth(b, FontSmall) > 236) shortDate(b, sizeof(b), n);
  gfxTextShadowFit(b, CX, stack ? 74 : 84, stack ? 236 : 250, FontSmall, dc);
  hourDraw(HS_SKY, n.t, n.valid);
  if(!n.wx) return;
  snprintf(b, sizeof(b), "%d°", uT(n.w.temp));
  gfxTextShadow(b, CX + 4, stack ? 277 : 270, FxR40, 0xFFFFFFu);
  char t1[40], t2[48];
  if(!weatherAlert(t1, sizeof(t1), t2, sizeof(t2))) strlcpy(t1, weatherConditionShort(n.w.code), sizeof(t1));
  gfxTextShadowFit(t1, CX, stack ? 312 : 308, stack ? 210 : 220, FontSmall, 0xFFFFFFu);
}

// ---- Cronografo: submostradores com umidade e temperatura ----
static void drawChrono(const Now &n)
{
  const float HX = 104.4f, HY = 180, TX = 180, TY = 255.6f;
  const uint32_t INK = 0xE8EEF6u;
  const bool f = feat.uTemp == 1;
  const int hum = n.wx ? n.w.hum : -1, temp = n.wx ? uT(n.w.temp) : -999;
  uint32_t k = gfxHash(gfxHash(gfxHash(gfxHash(gfxHash(gfxHash(1, "crono"), hum), temp), f), n.valid ? n.t.tm_mday : 0), uiLang);
  k = gfxHash(k, netConnected());
  if(!gfxLayer(k))
  {
    if(!gfxImage("dial_chrono"))
    {
      gfxGradientV(0x14304Cu, 0x0E2338u, 0x0A1828u);
      for(int i = 0; i < 60; i++) gfxTick(CX, CY, i % 5 ? 164 : 140, 170, i * 6, i % 5 ? 1.2f : 4, INK);
      for(const auto &o : {HX, TX}) { const float y = o == HX ? HY : TY; gfxDot(o, y, 46, 0x07111Cu); for(int i = 0; i <= 20; i++) gfxTick(o, y, 37, i % 5 ? 40 : 43, -135 + i * 13.5f, 1.2f, INK); }
      canvas.fillRect(280, 168, 40, 24, 0xD8D8D4u);
    }
    char b[24]; float x, y;
    for(int i = 0; i < 5; i++)
    {
      snprintf(b, sizeof(b), "%d", i * 25); gfxPt(HX, HY, 27.5f, -135 + i * 67.5f, x, y); gfxText(b, lroundf(x), lroundf(y), FxR11, INK);
      snprintf(b, sizeof(b), "%d", f ? 20 + i * 25 : -10 + i * 15); gfxPt(TX, TY, 27.5f, -135 + i * 67.5f, x, y); gfxText(b, lroundf(x), lroundf(y), FxR11, INK);
    }
    gfxText("%", HX, HY + 33, FxR11, INK);
    gfxText(uTsym(), TX, TY + 33, FxR11, INK);
    if(n.valid) { snprintf(b, sizeof(b), "%d", n.t.tm_mday); gfxText(b, 300, 180, FontSmall, 0x14171Bu); }
    if(!netConnected()) gfxText(T("no network","sem rede","sin red"), CX, 130, FxR11, 0xFFD65Au);
    if(hum >= 0) gfxNeedle(HX, HY, -135 + constrain(hum, 0, 100) * 2.7f, 35, 9, 2.6f, 0xF0F3F7u);
    if(temp > -999) gfxNeedle(TX, TY, -135 + constrain((temp - (f ? 20.0f : -10.0f)) / (f ? 100 : 60), 0.0f, 1.0f) * 270, 35, 9, 2.6f, 0xF0F3F7u);
    gfxDot(HX, HY, 3.6f, 0xDFE4EAu); gfxDot(TX, TY, 3.6f, 0xDFE4EAu);
    gfxLayerSave(k);
  }
  if(!n.valid) return;
  // segundos em 5 batidas por segundo, como um relogio mecanico
  static int lastSec = -1; static uint32_t secAt = 0;
  if(n.t.tm_sec != lastSec) { lastSec = n.t.tm_sec; secAt = millis(); }
  const float s = n.t.tm_sec + min(4, (int)((millis() - secAt) / 200)) / 5.0f, m = n.t.tm_min + s / 60, h = n.t.tm_hour % 12 + m / 60;
  gfxHand(h * 30, 92, 20, 12);
  gfxHand(m * 6, 143, 22, 9.5f);
  if(cfg.showSeconds)
  {
    gfxNeedle(CX, CY, s * 6, 158, 36, 1.9f, 0xE8542Fu, 100);
    gfxTick(CX, CY, -38, -20, s * 6, 4.6f, 0xE8542Fu);
    gfxDot(CX, CY, 6, 0xE8542Fu);
  }
  gfxDot(CX, CY, 2.8f, 0xF3F5F8u);
}

// ---- Natal: vila com neve caindo, treno e a Lua de verdade ----
static float rnd01(uint32_t i) { i = (i ^ 61) ^ (i >> 16); i *= 9; i ^= i >> 4; i *= 0x27D4EB2Du; i ^= i >> 15; return (i & 0xFFFF) / 65535.0f; }

static void drawXmas(const Now &n)
{
  const uint32_t ms = millis();
  char b[64];
  uint32_t k = gfxHash(gfxHash(1, "natal"), n.valid ? n.t.tm_yday * 24 + n.t.tm_hour : -1);
  if(!gfxLayer(k))
  {
    gfxPhoto("bg_xmas", 0x0A1230u, 0x20305Cu, 0xB8C4DCu);
    gfxGlow(252, 48, 60, 0xC9D8FFu, (uint8_t)(10 + skyMoonIllum() * 80));
    moonDisc(252, 48, 19, skyMoonAge(), true);
    gfxShade(228, LCD_H, 0x04070Bu, 0, 165);
    gfxLayerSave(k);
  }
  // treno: cruza o ceu a cada 30 s; as arvores (mais escuras que o ceu) ficam na frente
  const float u = (ms % 30000) / 22000.0f;
  if(u < 1)
  {
    size_t len = 0; const uint8_t *sl = packFind("sleigh", &len);
    const int W = 96, H = 34, x0 = -W + (int)(u * (LCD_W + W)), y0 = 44 - (int)(sinf(u * PI) * 22);
    if(sl && len == (size_t)W * H * 2)
    {
      sl += (size_t)((ms / 110) & 3) * (W * H / 2);
      uint16_t *buf = (uint16_t *)canvas.getBuffer();
      for(int y = 0; y < H; y++)
        for(int x = 0; x < W; x++)
        {
          const int px = x0 + x, py = y0 + y; if((unsigned)px >= LCD_W || (unsigned)py >= LCD_H) continue;
          const uint8_t v = sl[(y * W + x) >> 1], a = ((x & 1) ? (v & 15) : (v >> 4)) * 17; if(!a) continue;
          uint16_t &p = buf[py * LCD_W + px]; p = gfxBlend(p, 0xDCE4F6u, (uint8_t)((a * 215) >> 8));
        }
    }
  }
  static const int16_t CH[][2] = {{122, 142}, {198, 108}, {270, 134}};
  for(int j = 0; j < 3; j++)
    for(int i = 0; i < 5; i++)
    {
      const float f = fmodf(ms / 6500.0f + i / 5.0f + j * 0.3f, 1.0f);
      gfxGlow(CH[j][0] + f * 14 + sinf(f * 6 + i) * 3, CH[j][1] - f * 50, 6 + f * 12, 0xE4EAF4u, (uint8_t)(sinf(f * PI) * 62));
    }
  for(int i = 0; i < 80; i++)
  {
    const float z = rnd01(i + 2), v = 0.010f + z * 0.022f;
    const float x = fmodf(rnd01(i + 900) * 380 + sinf(ms / (1700.0f + i * 20) + i) * 12 + ms * 0.004f, 380) - 10, y = fmodf(rnd01(i + 400) * 380 + ms * v, 380) - 10;
    gfxDot(x, y, z < 0.85f ? 0.7f + z * 1.1f : 2.6f, 0xFFFFFFu, z < 0.85f ? 200 : 90);
  }
  const bool rim = hourOnRim(); if(!rim) hourDraw(HS_XMAS, n.t, n.valid);
  if(!netConnected()) strlcpy(b, T("No network","Sem rede","Sin red"), sizeof(b));
  else if(!n.valid) strlcpy(b, T("Waiting for time…","Aguardando a hora…","Esperando la hora…"), sizeof(b));
  else shortDate(b, sizeof(b), n);
  gfxTextShadowFit(b, CX, hourSubY(325, n.t), 190, FxR15, 0xFFFFFFu);
  if(rim) hourDraw(HS_XMAS, n.t, n.valid);
}

// ---- Classico (mostrador dourado) ----
static void hand(float deg, float len, float tail, float r0, float r1, uint32_t col, uint32_t shadow)
{
  const float a = (deg - 90) * DEG_TO_RAD, ca = cosf(a), sa = sinf(a);
  const int x0 = CX - ca * tail, y0 = CY - sa * tail, x1 = CX + ca * len, y1 = CY + sa * len;
  if(shadow != 0xFFFFFFFF) canvas.drawWedgeLine(x0 + 2, y0 + 3, x1 + 2, y1 + 3, r0, r1, shadow);
  canvas.drawWedgeLine(x0, y0, x1, y1, r0, r1, col);
}

static void classicFallback()
{
  canvas.fillScreen(0x07071Au);
  canvas.drawCircle(CX, CY, 170, 0xF2C66Du); canvas.drawCircle(CX, CY, 163, 0x967A46u);
  for(int i = 0; i < 60; i++)
  {
    const float a = (i * 6 - 90) * DEG_TO_RAD; const bool big = i % 5 == 0;
    canvas.drawWideLine(CX + cosf(a) * (big ? 144 : 150), CY + sinf(a) * (big ? 144 : 150), CX + cosf(a) * 158, CY + sinf(a) * 158, big ? 1.6f : 0.6f, big ? 0xF2C66Du : 0x967A46u);
  }
  canvas.drawCircle(CX, 270, 38, 0x967A46u);
}

static void drawClassic(const Now &n)
{
  const uint32_t GOLD = 0xF2C66Du;
  if(!gfxImage("dial_classic")) classicFallback();
  char b[32];
  if(n.valid)
  {
    snprintf(b, sizeof(b), "%s %d %s", WD3[n.t.tm_wday], n.t.tm_mday, MON3[n.t.tm_mon]);
    gfxTextSpaced(b, CX, 98, FxCinzel14, 0xC9B98Eu, 2);
  }
  if(n.wx)
  {
    weatherIcon(CX, 258, 30, n.w.code, n.w.day, 0x0A0A20u);
    snprintf(b, sizeof(b), "%d°", uT(n.w.temp));
    gfxText(b, CX + 2, 287, FxCinzel20, 0xF6F3FFu);
  }
  netBadge(126, 0xFFD65Au);
  if(!n.valid) return;
  const float s = n.t.tm_sec, m = n.t.tm_min + s / 60.0f, h = (n.t.tm_hour % 12) + m / 60.0f;
  hand(h * 30, 88, 16, 5.0f, 1.6f, 0xF6F3FFu, 0x04040Eu);
  hand(m * 6, 134, 18, 3.6f, 1.0f, 0xF6F3FFu, 0x04040Eu);
  hand(s * 6, 142, 30, 1.1f, 0.8f, GOLD, 0xFFFFFFFF);
  const float a = (s * 6 - 90) * DEG_TO_RAD;
  canvas.fillSmoothCircle(CX - cosf(a) * 26, CY - sinf(a) * 26, 4, GOLD);
  canvas.fillSmoothCircle(CX, CY, 7, GOLD);
  canvas.fillSmoothCircle(CX, CY, 2, 0x0B0C24u);
}

// ---- Anel 24 h ----
static void drawRing(const Now &n)
{
  if(!gfxImage("bg_obsidian")) gfxBackground();
  WxHour hs[24]; const int nh = weatherHours(hs, 24);
  float temps[24]; int prob[24]; bool have[24];
  for(int i = 0; i < 24; i++) have[i] = false;
  for(int i = 0; i < nh; i++)
  {
    struct tm t; localtime_r(&hs[i].t, &t);
    temps[t.tm_hour] = hs[i].temp; prob[t.tm_hour] = hs[i].prob; have[t.tm_hour] = true;
  }
  for(int h = 0; h < 24; h++)
  {
    const float a0 = h * 15 + 1.2f;
    gfxArc(CX, CY, 152, 166, a0, a0 + 12.6f, have[h] ? tempColor(temps[h]) : 0x1E3A35u, have[h] ? 255 : 200);
    if(have[h] && prob[h] >= 50)
    {
      const float a = (h * 15 + 7.5f - 90) * DEG_TO_RAD;
      canvas.fillSmoothCircle(CX + cosf(a) * 142, CY + sinf(a) * 142, 2.6f, 0x5AA9FFu);
    }
  }
  static const char *const L[] = {"0h", "6h", "12h", "18h"};
  for(int k = 0; k < 4; k++)
  {
    const float a = (k * 90 - 90) * DEG_TO_RAD;
    gfxText(L[k], CX + cosf(a) * 126, CY + sinf(a) * 126, FontSmall, 0x6E9A90u);
  }
  char b[64];
  if(n.valid)
  {
    const float a = ((n.t.tm_hour + n.t.tm_min / 60.0f) * 15 - 90) * DEG_TO_RAD;
    const int x = CX + cosf(a) * 159, y = CY + sinf(a) * 159;
    canvas.fillSmoothCircle(x, y, 10, 0x071311u);
    canvas.fillSmoothCircle(x, y, 6, 0xFFFFFFu);
    snprintf(b, sizeof(b), "%s %d %s", wd3[uiLang][n.t.tm_wday], n.t.tm_mday, mon3[uiLang][n.t.tm_mon]);
    gfxText(b, CX, 108, FontSmall, C_MUTED);
    snprintf(b, sizeof(b), "%02d:%02d", n.t.tm_hour, n.t.tm_min);
    gfxText(b, CX, 162, FxClockL, C_TEXT);
  }
  else gfxText("--:--", CX, 162, FxClockL, C_MUTED);
  netBadge(84, C_WARN);
  if(n.wx)
  {
    int hiH = -1; float hi = -99;
    for(int i = 0; i < nh && i < 16; i++) if(hs[i].temp > hi) { hi = hs[i].temp; hiH = i; }
    if(hiH >= 0)
    {
      struct tm t; localtime_r(&hs[hiH].t, &t);
      snprintf(b, sizeof(b), T("%d° · max %d° at %dh","%d° · máx %d° às %dh","%d° · máx %d° a las %dh"), uT(n.w.temp), uT(hi), t.tm_hour);
    }
    else snprintf(b, sizeof(b), "%d°", uT(n.w.temp));
    gfxTextFit(b, CX, 210, 230, FontBody, tempColor(n.w.temp));
    int r0 = -1, r1 = -1;
    for(int i = 0; i < nh && i < 16; i++) if(hs[i].prob >= 50) { if(r0 < 0) r0 = i; r1 = i; }
    if(r0 >= 0)
    {
      struct tm a, z; localtime_r(&hs[r0].t, &a); time_t te = hs[r1].t + 3600; localtime_r(&te, &z);
      snprintf(b, sizeof(b), T("rain %dh–%dh","chuva %dh–%dh","lluvia %dh–%dh"), a.tm_hour, z.tm_hour);
      gfxText(b, CX, 236, FontSmall, 0x5AA9FFu);
    }
    else gfxText(weatherConditionShort(n.w.code), CX, 236, FontSmall, C_MUTED);
  }
}

// ---- Minimal ----
static void drawMinimal(const Now &n)
{
  skyDraw(false);
  gfxDim(105);
  char b[32];
  if(n.valid) snprintf(b, sizeof(b), "%02d", n.t.tm_hour); else strlcpy(b, "--", sizeof(b));
  gfxText(b, 124, 128, FxMinimal, 0xFFFFFFu);
  if(n.valid) snprintf(b, sizeof(b), "%02d", n.t.tm_min); else strlcpy(b, "--", sizeof(b));
  gfxText(b, 124, 228, FxMinimal, C_ACCENT);
  if(n.wx)
  {
    weatherIcon(262, 104, 58, n.w.code, n.w.day, 0x101820u);
    snprintf(b, sizeof(b), "%d°", uT(n.w.temp));
    gfxText(b, 262, 170, FontTitle, 0xFFFFFFu);
    gfxTextFit(weatherConditionShort(n.w.code), 262, 198, 124, FontSmall, 0xB8C8D4u);
  }
  if(n.valid)
  {
    snprintf(b, sizeof(b), "%s %d", WD3[n.t.tm_wday], n.t.tm_mday);
    gfxText(b, 262, 224, FontSmall, 0x8FA6B4u);
  }
  if(n.wx)
  {
    snprintf(b, sizeof(b), T("↑ %d°   ↓ %d°   %d%% rain","↑ %d°   ↓ %d°   %d%% chuva","↑ %d°   ↓ %d°   %d%% lluvia"), uT(n.w.tmax), uT(n.w.tmin), n.w.rainProb);
    gfxTextFit(b, CX, 290, 250, FontSmall, 0xB8C8D4u);
  }
  netBadge(52, C_WARN);
}

// ---- Cockpit ----
static void box(int x, int y, const char *label, const char *value, uint32_t col)
{
  const int w = max(gfxTextWidth(value, FxMono20), gfxTextWidth(label, FxMono14)) + 14, h = 40;
  canvas.fillRect(x - w / 2, y - h / 2, w, h, 0x050606u);
  canvas.drawRect(x - w / 2, y - h / 2, w, h, 0x3A4045u);
  gfxText(label, x, y - 9, FxMono14, 0x9AA0A6u);
  gfxText(value, x, y + 9, FxMono20, col);
}

static void drawCockpit(const Now &n)
{
  if(!gfxImage("dial_cockpit"))
  {
    canvas.fillScreen(0x0A0B0Cu);
    for(int i = 0; i < 60; i++)
    {
      const float a = (i * 6 - 90) * DEG_TO_RAD; const bool big = i % 5 == 0;
      canvas.drawWideLine(CX + cosf(a) * (big ? 146 : 152), CY + sinf(a) * (big ? 146 : 152), CX + cosf(a) * 162, CY + sinf(a) * 162, big ? 1.7f : 0.6f, big ? 0xF2F2EEu : 0x6A7075u);
    }
  }
  char b[24];
  const time_t now = time(nullptr); struct tm u; gmtime_r(&now, &u);
  if(n.valid) snprintf(b, sizeof(b), "%02d:%02d", u.tm_hour, u.tm_min); else strlcpy(b, "--:--", sizeof(b));
  box(CX, 104, "UTC", b, 0x3FD0FFu);
  if(n.wx)
  {
    snprintf(b, sizeof(b), "%+d°", uT(n.w.temp)); box(118, 216, "OAT", b, 0xFFB020u);
    snprintf(b, sizeof(b), "%03d/%02d", ((n.w.windDir + 5) / 10 * 10) % 360, (int)lroundf(n.w.wind / 1.852f)); box(242, 216, T("WIND","VENTO","VIENTO"), b, 0x6CFF8Au);
    snprintf(b, sizeof(b), "%d", (int)lroundf(n.w.pressure)); box(CX, 262, "QNH", b, 0xF2F2EEu);
  }
  netBadge(140, 0xFFB020u);
  if(!n.valid) return;
  const float s = n.t.tm_sec, m = n.t.tm_min + s / 60.0f, h = (n.t.tm_hour % 12) + m / 60.0f;
  hand(h * 30, 86, 12, 4.2f, 3.2f, 0xF2F2EEu, 0x000000u);
  hand(m * 6, 128, 14, 3.0f, 2.0f, 0xF2F2EEu, 0x000000u);
  hand(s * 6, 142, 26, 1.2f, 1.2f, 0xFFB020u, 0xFFFFFFFF);
  canvas.fillSmoothCircle(CX, CY, 6, 0xFFB020u);
}

// ================= Vintage =================
static void breguet(float deg, float len, float ring, uint32_t col)
{
  const float a = (deg - 90) * DEG_TO_RAD;
  canvas.drawWideLine(CX, CY, CX + cosf(a) * len, CY + sinf(a) * len, 1.3f, col);
  const float rx = CX + cosf(a) * ring, ry = CY + sinf(a) * ring;
  gfxArc(rx, ry, 5.2f, 8.0f, 0, 359.99f, col, 255);
  canvas.drawWedgeLine(CX + cosf(a) * (ring + 7), CY + sinf(a) * (ring + 7), CX + cosf(a) * len, CY + sinf(a) * len, 2.2f, 0.4f, col);
}

static void drawPocket(const Now &n)
{
  if(!gfxImage("dial_pocket")) canvas.fillScreen(0xF1E6CCu);
  const uint32_t INK = 0x2A2218u, STEEL = 0x22408Au;
  char b[48];
  if(n.wx) { snprintf(b, sizeof(b), "%d° · %s", uT(n.w.temp), weatherConditionShort(n.w.code)); for(char *p = b; *p; p++) if(*p >= 'A' && *p <= 'Z') *p += 32; gfxTextFit(b, CX, 140, 160, FxFellIt18, 0x6B5530u); }
  netBadge(160, 0xA0522Du);
  if(!n.valid) return;
  const float s = n.t.tm_sec, m = n.t.tm_min + s / 60.0f, h = (n.t.tm_hour % 12) + m / 60.0f;
  const float sa = (s * 6 - 90) * DEG_TO_RAD;
  canvas.drawWideLine(CX - cosf(sa) * 6, 248 - sinf(sa) * 6, CX + cosf(sa) * 25, 248 + sinf(sa) * 25, 0.7f, INK);
  canvas.fillSmoothCircle(CX, 248, 2, INK);
  breguet(h * 30, 82, 54, STEEL);
  breguet(m * 6, 128, 98, STEEL);
  canvas.fillSmoothCircle(CX, CY, 5, STEEL);
}

// ================= Painel de aviao =================
static void drawAltimeter(const Now &n)
{
  if(!gfxImage("dial_alt")) canvas.fillScreen(0x08090Au);
  char b[16];
  if(n.valid) { snprintf(b, sizeof(b), "%02d %s", n.t.tm_mday, MON3[n.t.tm_mon]); gfxText(b, 241, 180, FxMono14, 0xE8E4D0u); }
  netBadge(140, 0xFFB020u);
  if(!n.valid) return;
  const float s = n.t.tm_sec, m = n.t.tm_min + s / 60.0f, h = (n.t.tm_hour % 12) + m / 60.0f;
  const float ha = (h * 30 - 90) * DEG_TO_RAD, na = ha + PI / 2;
  canvas.fillTriangle(CX + cosf(ha) * 70, CY + sinf(ha) * 70, CX + cosf(na) * 11, CY + sinf(na) * 11, CX - cosf(na) * 11, CY - sinf(na) * 11, 0xE8E4D0u);
  hand(m * 6, 118, 18, 1.8f, 1.6f, 0xE8E4D0u, 0x000000u);
  canvas.fillSmoothCircle(CX, CY, 7, 0x2A2D30u);
  gfxArc(CX, CY, 6, 7.4f, 0, 359.99f, 0xE8E4D0u, 255);
}

static void drawAttitude(const Now &n)
{
  if(!gfxImage("bezel_av")) canvas.fillScreen(0x141618u);
  const float t = millis() / 1000.0f;
  const float roll = 11 * sinf(t * 2 * PI / 9.0f) * DEG_TO_RAD, pitch = 9 * sinf(t * 2 * PI / 13.0f);
  const float cr = cosf(roll), sr = sinf(roll), R = 138;
  uint16_t *buf = (uint16_t *)canvas.getBuffer();
  for(int y = CY - R; y <= CY + R; y++)
    for(int x = CX - R; x <= CX + R; x++)
    {
      const float dx = x - CX, dy = y - CY, d2 = dx * dx + dy * dy;
      if(d2 > (R + 1) * (R + 1)) continue;
      const float cov = constrain(R - sqrtf(d2) + 0.5f, 0.0f, 1.0f);
      const float h = (dy - pitch) * cr - dx * sr;   // distancia ao horizonte (positivo = terra)
      uint32_t c;
      if(h < 0) c = mixc(0x5BA8E8u, 0x2E7FD0u, -h / 140.0f);
      else c = mixc(0x8A5A30u, 0x5E3A1Cu, h / 140.0f);
      uint16_t &p = buf[y * LCD_W + x];
      p = gfxBlend(p, c, (uint8_t)(cov * 255));
    }
  // horizonte e escada de arfagem (giram juntos)
  auto L = [&](float off, float half, float w) {
    const float x0 = -half, x1 = half, y = off + pitch;
    canvas.drawWideLine(CX + x0 * cr - y * sr, CY + x0 * sr + y * cr, CX + x1 * cr - y * sr, CY + x1 * sr + y * cr, w, 0xFFFFFFu);
  };
  L(0, 132, 1.2f);
  L(-22, 26, 0.8f); L(-44, 42, 0.8f); L(22, 26, 0.8f); L(44, 42, 0.8f);
  gfxArc(CX, CY, 138, 145, 0, 359.99f, 0x3A3E42u, 255);
  for(int a : {-60, -45, -30, -20, -10, 0, 10, 20, 30, 45, 60})
  {
    const float r = (a - 90) * DEG_TO_RAD, r0 = (a % 30) ? 130 : 122;
    canvas.drawWideLine(CX + cosf(r) * r0, CY + sinf(r) * r0, CX + cosf(r) * 138, CY + sinf(r) * 138, (a % 30) ? 0.8f : 1.4f, 0xFFFFFFu);
  }
  canvas.fillTriangle(CX, 44, CX - 8, 30, CX + 8, 30, 0xFFB020u);
  // aviao (fixo)
  canvas.drawWideLine(108, CY + 6, 154, CY + 6, 2.6f, 0xFFB020u); canvas.drawWideLine(154, CY + 6, 164, CY + 16, 2.6f, 0xFFB020u);
  canvas.drawWideLine(252, CY + 6, 206, CY + 6, 2.6f, 0xFFB020u); canvas.drawWideLine(206, CY + 6, 196, CY + 16, 2.6f, 0xFFB020u);
  canvas.fillSmoothCircle(CX, CY + 6, 4, 0xFFB020u);
  char b[32];
  if(n.valid) snprintf(b, sizeof(b), "%02d:%02d", n.t.tm_hour, n.t.tm_min); else strlcpy(b, "--:--", sizeof(b));
  const int w = gfxTextWidth(b, FxMono30) + 20;
  gfxBlendRoundRect(CX - w / 2, 106, w, 40, 4, 0x000000u, 140, 0xFFFFFFu, 220);
  gfxText(b, CX, 127, FxMono30, 0xFFFFFFu);
  if(n.wx)
  {
    snprintf(b, sizeof(b), T("%d° · WIND %03d/%02d","%d° · VENTO %03d/%02d","%d° · VIENTO %03d/%02d"), uT(n.w.temp), ((n.w.windDir + 5) / 10 * 10) % 360, (int)lroundf(n.w.wind / 1.852f));
    gfxTextShadow(b, CX, 252, FxMono14, 0xFFFFFFu);
  }
  netBadge(280, 0xFFB020u);
}

static void drawHsi(const Now &n)
{
  if(!gfxImage("bezel_av")) canvas.fillScreen(0x141618u);
  canvas.fillSmoothCircle(CX, CY, 142, 0x08090Au);
  gfxArc(CX, CY, 140, 144, 0, 359.99f, 0x3A3E42u, 255);
  const float m = n.valid ? n.t.tm_min + n.t.tm_sec / 60.0f : 0;
  size_t len = 0;
  const uint8_t *rose = packFind("rose_280", &len);
  if(rose && len == 280 * 280 / 2) gfxMaskRotated(rose, 280, CX, CY, -m * 6, 0xE8E4D0u);
  canvas.fillTriangle(CX, 46, CX - 8, 32, CX + 8, 32, 0xFFB020u);
  static const int16_t PL[][2] = {{180,120},{188,172},{222,186},{222,194},{188,188},{184,222},{196,232},{196,238},{180,234},{164,238},{164,232},{176,222},{172,188},{138,194},{138,186},{172,172},{180,120}};
  for(int i = 0; i + 1 < (int)(sizeof(PL) / sizeof(PL[0])); i++) canvas.drawWideLine(PL[i][0], PL[i][1], PL[i + 1][0], PL[i + 1][1], 1.1f, 0xFFB020u);
  char b[16];
  snprintf(b, sizeof(b), "%03d", ((int)lroundf(m * 6)) % 360);
  const int w = gfxTextWidth(b, FxMono20) + 14;
  canvas.fillRect(CX - w / 2, 64, w, 24, 0x000000u); canvas.drawRect(CX - w / 2, 64, w, 24, 0xE8E4D0u);
  gfxText(b, CX, 76, FxMono20, 0xE8E4D0u);
  if(n.valid) snprintf(b, sizeof(b), "%02d:%02d", n.t.tm_hour, n.t.tm_min); else strlcpy(b, "--:--", sizeof(b));
  const int w2 = gfxTextWidth(b, FxMono30) + 18;
  gfxBlendRoundRect(CX - w2 / 2, 250, w2, 38, 6, 0x000000u, 200);
  gfxText(b, CX, 270, FxMono30, 0x3FD0FFu);
  netBadge(300, 0xFFB020u);
}

// ---- Simples (como a primeira versao) ----
static void drawSimple(const Now &n)
{
  gfxBackground();
  for(int i = 0; i < 60; i++)
  {
    const float a = (i * 6 - 90) * DEG_TO_RAD;
    const bool big = i % 5 == 0;
    const bool lit = n.valid && cfg.showSeconds && i <= n.t.tm_sec;
    canvas.fillSmoothCircle(CX + cosf(a) * 163, CY + sinf(a) * 163, big ? 3 : 2, lit ? C_ACCENT : (big ? C_RING2 : C_RING));
  }
  if(netConnected()) gfxWifiBars(CX - 14, 78, netRssi(), C_ACCENT, C_RING);
  else gfxText(netApActive() ? T("Setup mode","Modo configuração","Modo configuración") : T("No network","Sem rede","Sin red"), CX, 70, FontSmall, C_WARN);
  char buf[48];
  if(n.valid) snprintf(buf, sizeof(buf), "%02d:%02d", n.t.tm_hour, n.t.tm_min); else strlcpy(buf, "--:--", sizeof(buf));
  gfxText(buf, CX, 158, FontClock, C_TEXT);
  if(n.valid)
  {
    if(n.wx) snprintf(buf, sizeof(buf), "%s  ·  %d°", WEEKDAYS[uiLang][n.t.tm_wday], uT(n.w.temp));
    else strlcpy(buf, WEEKDAYS[uiLang][n.t.tm_wday], sizeof(buf));
    gfxText(buf, CX, 238, FontBody, C_MUTED);
    snprintf(buf, sizeof(buf), T("%d %s","%d de %s","%d de %s"), n.t.tm_mday, MONTHS[uiLang][n.t.tm_mon]);
    gfxText(buf, CX, 268, FontBody, C_TEXT);
  }
  else gfxText(T("Waiting for time…","Aguardando a hora…","Esperando la hora…"), CX, 250, FontBody, C_MUTED);
}

// Datas: Natal (18 a 26/12), Ano Novo (27/12 a 1/1) e festa junina (12 a 29/6; so em portugues e espanhol)
static int dateOf(const struct tm &t)
{
  if(t.tm_mon == 11 && t.tm_mday >= 18) return t.tm_mday <= 26 ? 2 : 3;
  if(t.tm_mon == 0 && t.tm_mday == 1) return 3;
  if(t.tm_mon == 5 && t.tm_mday >= 12 && t.tm_mday <= 29 && uiLang != LANG_EN) return 1;
  return 0;
}
static uint16_t periodOf(const struct tm &t) { const int d = dateOf(t); return d ? (uint16_t)((t.tm_year + 1900 - (t.tm_mon == 0)) * 4 + d) : 0; }   // 1/1 ainda e a epoca do ano que passou
uint16_t clockDatePeriod() { if(!netTimeValid()) return 0; const time_t now = time(nullptr); struct tm t; localtime_r(&now, &t); return periodOf(t); }

uint8_t clockStyle()
{
  if(artDemoOn()) return CLK_NEWYEAR;
  if(!feat.autoDates || crashSafeMode()) return feat.cStyle;
  static const uint8_t BY[4] = {0, CLK_FIRE, CLK_XMAS, CLK_NEWYEAR}; const uint16_t p = clockDatePeriod();
  return p && p != feat.dateSkip ? BY[p & 3] : feat.cStyle;
}

bool clockCalls()
{
  if(artDemoOn()) return true;
  if(clockStyle() != CLK_NEWYEAR || !netTimeValid()) return false;
  const time_t now = time(nullptr); struct tm t; localtime_r(&now, &t); return artNewYearNow(t) && (t.tm_mon == 11 || t.tm_min < 2);
}

void clockDraw()
{
  const Now n = snap(); const uint8_t style = clockStyle();
  if(artIs(style)) { artDraw(style, n); return; }
  artTrim();   // saiu de um relogio animado: devolve a memoria dele
  switch(style)
  {
    case CLK_CLASSIC: drawClassic(n); break;
    case CLK_RING: drawRing(n); break;
    case CLK_MINIMAL: drawMinimal(n); break;
    case CLK_COCKPIT: drawCockpit(n); break;
    case CLK_SIMPLE: drawSimple(n); break;
    case CLK_POCKET: drawPocket(n); break;
    case CLK_ALTIMETER: drawAltimeter(n); break;
    case CLK_ATTITUDE: drawAttitude(n); break;
    case CLK_HSI: drawHsi(n); break;
    case CLK_CHRONO: drawChrono(n); break;
    case CLK_XMAS: drawXmas(n); break;
    default: drawReal(n); break;
  }
}

uint32_t clockFrameMs()
{
  const uint8_t style = clockStyle(); if(artIs(style)) return artFrameMs(style);
  switch(style)
  {
    case CLK_REAL: { const uint32_t f = skyFrameMs(); return feat.hModel == HM_HANDS && cfg.showSeconds ? (f ? min(f, (uint32_t)200) : 200) : f; }
    case CLK_CHRONO: return cfg.showSeconds ? 200 : 0;
    case CLK_XMAS: return 60;        // neve
    case CLK_ATTITUDE: return 80;    // horizonte balancando
    case CLK_HSI: return 250;        // rosa girando com os segundos
    default: return 0;
  }
}
