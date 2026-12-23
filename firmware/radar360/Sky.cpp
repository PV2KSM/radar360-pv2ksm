#include "Sky.h"
#include "Gfx.h"
#include "Feat.h"
#include "Weather.h"
#include "Net.h"
#include "Pack.h"
#include "Moon.h"
#include <time.h>
#include <math.h>
#include <esp_heap_caps.h>

static const char *const NAMES[SKY_COUNT] = {
  "sky_clear_day", "sky_partly_day", "sky_cloudy_day", "sky_rain_day", "sky_storm", "sky_fog",
  "sky_clear_night", "sky_partly_night", "sky_cloudy_night", "sky_rain_night", "sky_dawn", "sky_dusk"};

const char *skySceneName(uint8_t s) { return s < SKY_COUNT ? NAMES[s] : NAMES[0]; }

static bool isRain(int c) { return (c >= 51 && c <= 67) || (c >= 80 && c <= 82); }

uint8_t skyScene()
{
  const time_t now = time(nullptr);
  struct tm t; localtime_r(&now, &t);
  WxNow n;
  if(!weatherNow(&n))
  {
    const int m = t.tm_hour * 60 + t.tm_min;
    if(abs(m - 6 * 60) < 40) return SKY_DAWN;
    if(abs(m - 18 * 60) < 40) return SKY_DUSK;
    return (m >= 6 * 60 && m < 18 * 60) ? SKY_CLEAR_DAY : SKY_CLEAR_NIGHT;
  }
  const bool sunValid = n.sunrise > 1700000000 && n.sunset > n.sunrise;
  // o nascer/por do sol de "hoje" pode estar um dia atrasado: compara so a hora do dia
  long sr = sunValid ? (long)(n.sunrise % 86400) : 6 * 3600, ss = sunValid ? (long)(n.sunset % 86400) : 18 * 3600;
  const long cur = (long)(now % 86400);
  const bool day = cur >= sr && cur < ss;
  const int c = n.code;
  if(c >= 95) return SKY_STORM;
  if(isRain(c)) return day ? SKY_RAIN_DAY : SKY_RAIN_NIGHT;
  if(c == 45 || c == 48) return SKY_FOG;
  auto near = [](long a, long b) { long d = labs(a - b); if(d > 43200) d = 86400 - d; return d < 45 * 60; };
  if(c <= 2 || c == 3)
  {
    if(near(cur, sr)) return SKY_DAWN;
    if(near(cur, ss)) return SKY_DUSK;
  }
  if(c == 0) return day ? SKY_CLEAR_DAY : SKY_CLEAR_NIGHT;
  if(c <= 2) return day ? SKY_PARTLY_DAY : SKY_PARTLY_NIGHT;
  return day ? SKY_CLOUDY_DAY : SKY_CLOUDY_NIGHT;   // nublado, neve
}

// ---- Fundo sem o pacote visual ----
static void fallback(uint8_t s)
{
  switch(s)
  {
    case SKY_CLEAR_DAY: case SKY_PARTLY_DAY: gfxGradientV(0x1A5CC8u, 0x3F86E2u, 0xBFE0F7u); break;
    case SKY_CLOUDY_DAY: case SKY_FOG: gfxGradientV(0x5C6E84u, 0x8496AAu, 0xC3CDD7u); break;
    case SKY_RAIN_DAY: gfxGradientV(0x3E4A58u, 0x5F6D7Cu, 0x9AA6B1u); break;
    case SKY_STORM: gfxGradientV(0x151A24u, 0x283140u, 0x4A5466u); break;
    case SKY_DAWN: gfxGradientV(0x2B3C78u, 0x9A6E9Cu, 0xFFC18Au); break;
    case SKY_DUSK: gfxGradientV(0x1C2756u, 0x7A4F8Eu, 0xFF9A62u); break;
    default: gfxGradientV(0x03060Fu, 0x0A1430u, 0x1E2E52u); break;
  }
}

// ---- Animacoes ----
static inline float hash(uint32_t i, uint32_t k)
{
  uint32_t x = i * 0x9E3779B1u ^ (k * 0x85EBCA77u);
  x ^= x >> 15; x *= 0x2C1B3C6Du; x ^= x >> 12; x *= 0x297A2D39u; x ^= x >> 15;
  return (x & 0xFFFFFFu) / 16777216.0f;
}

// Gotas que escorrem no vidro (a foto ja traz as gotas paradas)
static void drips(uint32_t ms, uint32_t light, uint32_t dark, int count)
{
  for(int i = 0; i < count; i++)
  {
    const float f = fmodf(ms / (5200.0f + i * 900) + hash(i, 3), 1.0f);
    const float x = 50 + hash(i, 4) * 260 + sinf(f * 14 + i) * 2.5f, y = -20 + f * f * 420, r = 3.0f + hash(i, 9) * 2.2f;
    for(int k = 0; k < 5; k++) gfxSeg(x, y - 78 + k * 15, x, y - 63 + k * 15, r * 0.3f, r * 0.3f, light, (uint8_t)(8 + k * 7));   // rastro molhado
    gfxDot(x, y - r * 0.25f, r, dark, 200);
    gfxDot(x, y + r * 0.45f, r * 0.72f, light, 190);
    gfxDot(x - r * 0.3f, y - r * 0.6f, r * 0.26f, 0xFFFFFFu, 220);
  }
}

static void lightning(uint32_t ms)
{
  const uint32_t cycle = 7300;
  const uint32_t n = ms / cycle, ph = ms % cycle;
  const bool on = ph < 110 || (ph > 190 && ph < 260);
  if(!on || hash(n, 11) < 0.25f) return;   // nem todo ciclo tem raio
  // clarao geral
  gfxBlendRect(0, 0, LCD_W, LCD_H, 0xDDE4FFu, ph < 110 ? 70 : 40);
  // raio ramificado
  float x = 80 + hash(n, 12) * 200, y = 30;
  for(int k = 0; k < 9; k++)
  {
    const float nx = x + (hash(n * 13 + k, 14) - 0.5f) * 46, ny = y + 18 + hash(n * 13 + k, 15) * 18;
    canvas.drawWideLine(x, y, nx, ny, 1.4f, 0xF4F2FFu);
    gfxBlendLine(x - 2, y, nx - 2, ny, 0xA9B8FFu, 120);
    gfxBlendLine(x + 2, y, nx + 2, ny, 0xA9B8FFu, 120);
    if(k == 3 || k == 6)
    {
      const float bx = nx + (hash(n, 20 + k) > 0.5f ? 1 : -1) * (20 + hash(n, 30 + k) * 20), by = ny + 26;
      gfxBlendLine(nx, ny, bx, by, 0xE6E9FFu, 200);
    }
    x = nx; y = ny;
    if(y > 230) break;
  }
}


// ---- Lua: fase do dia e caminho real no ceu (nasce, sobe, se poe) ----
struct MoonPos { float alt, az, dist; };
static MoonPos moonPos(time_t when = 0)
{
  if(!when) when = time(nullptr);
  // Posicao aproximada (precisao de ~1 grau, suficiente para a tela)
  const double d = when / 86400.0 + 2440587.5 - 2451545.0;
  const double R = M_PI / 180;
  const double L = 218.316 + 13.176396 * d, M = 134.963 + 13.064993 * d, F = 93.272 + 13.229350 * d;
  const double lon = (L + 6.289 * sin(M * R)) * R, lat = 5.128 * sin(F * R) * R, e = 23.439 * R;
  const double ra = atan2(sin(lon) * cos(e) - tan(lat) * sin(e), cos(lon));
  const double dec = asin(sin(lat) * cos(e) + cos(lat) * sin(e) * sin(lon));
  const double gmst = fmod(280.46061837 + 360.98564736629 * d, 360.0) * R;
  const double H = gmst + feat.lon * R - ra, phi = feat.lat * R;
  const double alt = asin(sin(phi) * sin(dec) + cos(phi) * cos(dec) * cos(H));
  double az = atan2(-cos(dec) * sin(H), sin(dec) * cos(phi) - cos(dec) * cos(H) * sin(phi));
  if(az < 0) az += 2 * M_PI;
  MoonPos m; m.alt = alt / R; m.az = az / R; m.dist = 385001 - 20905 * cos(M * R);
  return m;
}

float skyMoonAlt(time_t t) { return moonPos(t).alt; }

float skyMoonAge()
{
  const double newMoon = 947182440.0;   // 2000-01-06 18:14 UTC
  double d = (time(nullptr) - newMoon) / 86400.0;
  d = fmod(d, 29.530588853); if(d < 0) d += 29.530588853;
  return (float)d;
}

float skyMoonIllum() { return (1 - cosf(skyMoonAge() / 29.530588853f * 2 * PI)) / 2; }

// Onde a lua aparece na tela: olhando para o lado do ceu por onde ela passa
// (norte no hemisferio sul). Some abaixo do horizonte.
static bool moonScreen(int &x, int &y, int &r)
{
  const MoonPos m = moonPos();
  if(m.alt < -1) return false;
  const float facing = feat.lat < 0 ? 0 : 180;
  float rel = m.az - facing; while(rel > 180) rel -= 360; while(rel < -180) rel += 360;
  // leste fica a direita olhando para o norte; a esquerda olhando para o sul
  const float side = feat.lat < 0 ? 1 : -1;
  x = CX + side * sinf(rel * DEG_TO_RAD) * 150;
  y = 286 - sinf(max(0.0f, m.alt) * DEG_TO_RAD) * 236;
  r = (int)lroundf(13 * 385001 / m.dist);   // perto do perigeu fica um pouco maior
  return true;
}

static void moon()
{
  int x, y, r;
  if(!moonScreen(x, y, r)) return;
  gfxGlow(x, y, r * 4, 0xC9D3F2u, (uint8_t)(20 + skyMoonIllum() * 60));
  moonDisc(x, y, r, skyMoonAge(), true);
}

static void shootingStar(uint32_t ms)
{
  const uint32_t cycle = 23000, ph = ms % cycle;
  if(ph > 700) return;
  const uint32_t n = ms / cycle;
  if(hash(n, 60) < 0.4f) return;
  const float t = ph / 700.0f;
  const float x0 = 60 + hash(n, 61) * 220, y0 = 40 + hash(n, 62) * 60;
  const float x = x0 + t * 110, y = y0 + t * 46;
  for(int k = 0; k < 6; k++) gfxBlendLine(x - (k + 1) * 9, y - (k + 1) * 3.8f, x - k * 9, y - k * 3.8f, 0xFFFFFFu, (uint8_t)(230 * (1 - k / 6.0f) * (1 - t * 0.6f)));
}

static void twinkle(uint32_t ms)
{
  for(int i = 0; i < 14; i++)
  {
    const float x = 20 + hash(i, 40) * 320, y = 20 + hash(i, 41) * 200;
    const float a = 0.5f + 0.5f * sinf(ms / 1000.0f * (1.2f + hash(i, 42) * 2) + hash(i, 43) * 6.28f);
    gfxBlendPixel(x, y, 0xFFFFFFu, (uint8_t)(a * 230));
    gfxBlendPixel(x + 1, y, 0xFFFFFFu, (uint8_t)(a * 90)); gfxBlendPixel(x - 1, y, 0xFFFFFFu, (uint8_t)(a * 90));
    gfxBlendPixel(x, y + 1, 0xFFFFFFu, (uint8_t)(a * 90)); gfxBlendPixel(x, y - 1, 0xFFFFFFu, (uint8_t)(a * 90));
  }
}

// Foto da cena com o escurecido do texto ja aplicado; fica na camada parada (so refaz quando a cena muda)
void skyDraw(bool animate, SkyLook look)
{
  const uint8_t s = skyScene();
  const bool night = s == SKY_CLEAR_NIGHT || s == SKY_PARTLY_NIGHT;
  uint32_t key = gfxHash(gfxHash(gfxHash(1, "ceu"), s), look);
  if(night) key = gfxHash(key, (int)(time(nullptr) / 300));   // a lua anda
  if(!gfxLayer(key))
  {
    if(!gfxImage(NAMES[s])) fallback(s);
    if(night && look != SKY_BLUR) moon();
    switch(look)
    {
      case SKY_CLOCK: gfxShade(0, LCD_H, 0x04080Eu, 26, 26); gfxShade(190, LCD_H, 0x04070Bu, 0, 165); break;
      case SKY_NOW: gfxShade(0, LCD_H, 0x04080Eu, 22, 22); gfxShade(160, 300, 0x04070Bu, 0, 180); gfxShade(300, LCD_H, 0x04070Bu, 180, 190); break;
      case SKY_BLUR: gfxBlur(122); break;
      default: break;
    }
    gfxLayerSave(key);
  }
  if(!animate || look == SKY_BLUR) return;
  const uint32_t ms = millis();
  switch(s)
  {
    case SKY_CLEAR_NIGHT: twinkle(ms); shootingStar(ms); break;
    case SKY_PARTLY_NIGHT: twinkle(ms); break;
    case SKY_RAIN_DAY: drips(ms, 0xE1E8ECu, 0x2C343Cu, 6); break;
    case SKY_RAIN_NIGHT: drips(ms, 0x8E9AA8u, 0x10141Au, 6); break;
    case SKY_STORM: drips(ms, 0xAEB9C6u, 0x161B22u, 7); lightning(ms); break;
    default: break;
  }
}

uint32_t skyFrameMs()
{
  switch(skyScene())
  {
    case SKY_RAIN_DAY: case SKY_RAIN_NIGHT: case SKY_STORM: return 50;   // gotas escorrendo
    case SKY_CLEAR_NIGHT: case SKY_PARTLY_NIGHT: return 100;             // estrelas
    default: return 0;                                                   // foto parada: so 1 quadro por segundo
  }
}
