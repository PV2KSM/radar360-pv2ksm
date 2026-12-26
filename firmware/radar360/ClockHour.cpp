#include "ClockHour.h"
#include "Gfx.h"
#include "Pack.h"
#include "Lang.h"
#include "Feat.h"
#include "Config.h"
#include <esp_heap_caps.h>
#include <math.h>

static const int SH_H = 104;          // altura das folhas de numeros
struct Sheet { const char *name; int cell; float base; float cy; float adv[11]; };   // tamanho da fonte na folha, linha do meio e larguras (0..9 e ":")
static const Sheet SH[] = {
  {"num_fina",     84, 120, 54, {70.1f, 43.4f, 70.8f, 72.2f, 71.4f, 67.1f, 68.0f, 63.5f, 69.8f, 68.0f, 30.5f}},
  {"num_forte",    84, 120, 54, {79.3f, 48.3f, 72.0f, 75.5f, 77.8f, 74.1f, 76.1f, 66.4f, 76.3f, 76.1f, 37.1f}},
  {"num_contorno", 88, 120, 54, {81.7f, 49.7f, 73.2f, 76.7f, 79.5f, 75.9f, 78.0f, 67.6f, 78.4f, 78.0f, 39.3f}},
  {"num_classica", 84, 110, 47, {52.5f, 36.5f, 44.2f, 43.0f, 49.8f, 45.0f, 51.1f, 47.2f, 53.8f, 51.1f, 22.0f}},
  {"num_digital",  84,  94, 52, {60.2f, 60.2f, 60.2f, 60.2f, 60.2f, 60.2f, 60.2f, 60.2f, 60.2f, 60.2f, 22.5f}},   // largura + espaco
};
enum { S_THIN, S_BOLD, S_LINE, S_CLASSIC, S_DIGITAL };

// Posicao em cada fundo: numa linha (x, y, tamanho) e empilhada (x, y do meio, tamanho); largura e tamanho do texto por extenso
struct Spot { int16_t x, y, z, ex, ey, ez, words, big, wy; };
static const Spot SP[HS_COUNT] = {
  {180, 150, 104, 180, 173,  92, 270, 2, 158},   // ceu
  {180, 278,  72, 180, 146,  98, 236, 2, 274},   // natal
  {180, 277,  62, 180, 132,  98, 236, 2, 268},   // ano novo
  {180,  44,  46, 180, 212, 118, 180, 1,  46},   // terra
  {180, 151,  38, 180, 146,  35,  96, 0, 150},   // buraco negro
  {180, 288,  58, 180, 150, 112, 222, 2, 279},   // aurora
  {180, 300,  54,  72, 196,  62, 204, 2, 291},   // fogueira
};

static uint8_t *A = nullptr, *S = nullptr;     // tinta e sombra da hora (uma vez por minuto); os quadros so misturam
static int bx0, by0, bx1, by1;
static uint32_t key = 0, usedAt = 0;

// JPEG do pacote direto para onde for usado, bloco a bloco: sem imagem inteira provisoria e com os 8 bits de cada cor
#include <lgfx/utility/lgfx_tjpgd.h>
struct JpgIn { const uint8_t *p; size_t left; void (*put)(void *, int, int, const uint8_t *); void *ctx; int w, h; };
bool jpgEach(const char *name, int w, int h, void (*put)(void *ctx, int x, int y, const uint8_t *rgb), void *ctx)
{
  size_t len = 0; const uint8_t *jpg = packFind(name, &len); if(!jpg) return false;
  const uint32_t POOL = 3900; void *pool = malloc(POOL); if(!pool) return false;
  JpgIn in = {jpg, len, put, ctx, w, h}; lgfxJdec jd;
  auto rd = [](void *dev, uint8_t *b, uint32_t n) -> uint32_t { JpgIn *q = (JpgIn *)dev; n = min((size_t)n, q->left); if(b) memcpy(b, q->p, n); q->p += n; q->left -= n; return n; };
  auto wr = [](void *dev, void *bmp, JRECT *r) -> uint32_t {
    JpgIn *q = (JpgIn *)dev; const uint8_t *c = (const uint8_t *)bmp;
    for(int y = r->top; y <= r->bottom; y++) for(int x = r->left; x <= r->right; x++, c += 3) if(x < q->w && y < q->h) q->put(q->ctx, x, y, c);
    return 1; };
  bool ok = lgfx_jd_prepare(&jd, rd, pool, POOL, &in) == JDR_OK && jd.width == w && jd.height == h;
  if(ok) ok = lgfx_jd_decomp(&jd, wr, 0) == JDR_OK;
  free(pool); return ok;
}

uint8_t *sheetGray(const char *name, int w, int h)
{
  uint8_t *px = (uint8_t *)heap_caps_malloc((size_t)w * h, MALLOC_CAP_SPIRAM); if(!px) return nullptr;
  struct C { uint8_t *p; int w; } c = {px, w};
  if(!jpgEach(name, w, h, [](void *q, int x, int y, const uint8_t *v) { C *k = (C *)q; k->p[y * k->w + x] = v[1]; }, &c)) { heap_caps_free(px); return nullptr; }
  return px;
}

static inline float sample(const uint8_t *p, int stride, int cell, float x, float y)   // x, y dentro da celula
{
  const int ix = (int)floorf(x), iy = (int)floorf(y); if(ix < 0 || iy < 0 || ix >= cell - 1 || iy >= SH_H - 1) return 0;
  const float fx = x - ix, fy = y - iy; const uint8_t *q = p + iy * stride + ix;
  return (q[0] * (1 - fx) + q[1] * fx) * (1 - fy) + (q[stride] * (1 - fx) + q[stride + 1] * fx) * fy;
}

void sheetDigit(const uint8_t *sheet, int cell, int idx, float cx, float cy, float size, uint32_t color, uint8_t alpha)
{
  if(!sheet) return;
  const float k = 120 / size, hw = cell / 2.0f / k, up = 54 / k, dn = (SH_H - 54) / k; const int st = cell * 11;
  uint16_t *buf = (uint16_t *)canvas.getBuffer(); const uint8_t *g = sheet + idx * cell;
  for(int y = max(0, (int)(cy - up)); y < min(LCD_H, (int)(cy + dn) + 1); y++)
    for(int x = max(0, (int)(cx - hw)); x < min(LCD_W, (int)(cx + hw) + 1); x++)
    {
      const int v = (int)sample(g, st, cell, (x + 0.5f - cx) * k + cell / 2.0f - 0.5f, (y + 0.5f - cy) * k + 53.5f);
      if(v > 6) { uint16_t &p = buf[y * LCD_W + x]; p = gfxBlend(p, color, (uint8_t)((v * alpha) >> 8)); }
    }
}

// ---- Tinta na camada de 8 bits ----
static void grow(float x0, float y0, float x1, float y1)
{
  bx0 = min(bx0, max(0, (int)floorf(x0))); by0 = min(by0, max(0, (int)floorf(y0)));
  bx1 = max(bx1, min(LCD_W - 1, (int)ceilf(x1))); by1 = max(by1, min(LCD_H - 1, (int)ceilf(y1)));
}

static void glyph(const uint8_t *px, const Sheet &f, int idx, float cx, float cy, float size)
{
  const float k = f.base / size, hw = f.cell / 2.0f / k, up = f.cy / k, dn = (SH_H - f.cy) / k; const int st = f.cell * 11, n = max(1, (int)ceilf(k));
  const float boost = size < 48 ? 1.18f : 1.0f;   // numeros pequenos ficariam apagados
  const uint8_t *g = px + idx * f.cell; const int y0 = (int)floorf(cy - up), y1 = (int)ceilf(cy + dn), x0 = (int)floorf(cx - hw), x1 = (int)ceilf(cx + hw);
  for(int y = max(0, y0); y <= min(LCD_H - 1, y1); y++)
    for(int x = max(0, x0); x <= min(LCD_W - 1, x1); x++)
    {
      float v = 0;
      for(int j = 0; j < n; j++) for(int i = 0; i < n; i++)
        v += sample(g, st, f.cell, (x + (i + 0.5f) / n - cx) * k + f.cell / 2.0f - 0.5f, (y + (j + 0.5f) / n - cy) * k + f.cy - 0.5f);
      v = v / (n * n) * boost; if(v < 7) continue;   // abaixo disso e ruido do JPEG
      uint8_t &d = A[y * LCD_W + x]; d = max((int)d, v > 238 ? 255 : (int)v);
    }
  grow(x0, y0, x1, y1);
}

static float runWidth(const Sheet &f, const char *s, float size) { float w = 0; for(; *s; s++) w += f.adv[*s == ':' ? 10 : *s - '0']; return w * size / f.base; }
static void run(int sheet, const char *s, float x, float y, float size, float spacing = 0)   // x = esquerda
{
  const Sheet &f = SH[sheet]; uint8_t *px = sheetGray(f.name, f.cell * 11, SH_H); if(!px) return;
  for(const char *p = s; *p; p++)
  {
    const int i = *p == ':' ? 10 : *p - '0'; const float w = f.adv[i] * size / f.base;
    glyph(px, f, i, x + w / 2, y, size); x += w + spacing;
  }
  heap_caps_free(px);
}
static void centered(int sheet, const char *s, float cx, float y, float size, float spacing = 0)
{
  run(sheet, s, cx - (runWidth(SH[sheet], s, size) + spacing * (strlen(s) - 1)) / 2, y, size, spacing);
}

// Sombra macia: borra a tinta (duas passadas de media) e guarda no plano S
static void soften(int r, int strength, int dy)
{
  const int X0 = max(0, bx0 - 2 * r), X1 = min(LCD_W - 1, bx1 + 2 * r), Y0 = max(0, by0 - 2 * r), Y1 = min(LCD_H - 1, by1 + 2 * r + dy), n = 2 * r + 1;
  uint8_t *ring = (uint8_t *)heap_caps_malloc(LCD_W * n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT); uint16_t *sum = (uint16_t *)heap_caps_malloc(LCD_W * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  uint8_t row[LCD_W];
  if(ring && sum)
    for(int pass = 0; pass < 2; pass++)
    {
      const uint8_t *src = pass ? S : A;
      memset(ring, 0, LCD_W * n); memset(sum, 0, LCD_W * 2);
      for(int y = Y0; y <= Y1 + r; y++)   // linha y entra; sai a linha y - r
      {
        memset(row, 0, sizeof(row));
        if(y <= Y1)
        {
          const uint8_t *p = src + y * LCD_W; int acc = 0;
          for(int x = X0; x <= min(X1, X0 + r - 1); x++) acc += p[x];
          for(int x = X0; x <= X1; x++) { if(x + r <= X1) acc += p[x + r]; row[x] = acc / n; if(x - r >= X0) acc -= p[x - r]; }
        }
        uint8_t *o = ring + (y - Y0) % n * LCD_W;
        for(int x = X0; x <= X1; x++) { sum[x] += row[x] - o[x]; o[x] = row[x]; }
        if(y - r >= Y0) { uint8_t *d = S + (y - r) * LCD_W; for(int x = X0; x <= X1; x++) d[x] = sum[x] / n; }
      }
    }
  heap_caps_free(ring); heap_caps_free(sum);
  // forca e deslocamento para baixo
  for(int y = Y1; y >= Y0; y--) for(int x = X0; x <= X1; x++) S[y * LCD_W + x] = y - dy >= Y0 ? min(235, S[(y - dy) * LCD_W + x] * strength / 100) : 0;
  bx0 = X0; bx1 = X1; by0 = Y0; by1 = Y1;
}

static void put(uint8_t *P, int x, int y, float cov, int v) { uint8_t &d = P[y * LCD_W + x]; d = (uint8_t)(d + (v - d) * cov); }
static void disc(uint8_t *P, float cx, float cy, float r, int v)
{
  for(int y = max(0, (int)(cy - r - 1)); y <= min(LCD_H - 1, (int)(cy + r + 1)); y++) for(int x = max(0, (int)(cx - r - 1)); x <= min(LCD_W - 1, (int)(cx + r + 1)); x++)
  { const float c = constrain(r + 0.5f - hypotf(x + 0.5f - cx, y + 0.5f - cy), 0.0f, 1.0f); if(c > 0) put(P, x, y, c, v); }
}
// Texto de uma fonte do pacote no plano da tinta (v = 0 recorta)
static void inkText(uint8_t *P, const char *s, float cx, float cy, const uint8_t *font, int v)
{
  LGFX_Sprite sp; sp.setColorDepth(lgfx::grayscale_8bit); const int W = 48, H = 34; if(!sp.createSprite(W, H)) return;
  sp.fillScreen(0); sp.loadFont(font); sp.setTextDatum(middle_center); sp.setTextColor(0xFFFFFFu, 0x000000u); sp.drawString(s, W / 2, H / 2);
  const uint8_t *q = (const uint8_t *)sp.getBuffer(); const int x0 = lroundf(cx) - W / 2, y0 = lroundf(cy) - H / 2;
  for(int y = 0; y < H; y++) for(int x = 0; x < W; x++) if(q[y * W + x] > 4 && (unsigned)(x0 + x) < LCD_W && (unsigned)(y0 + y) < LCD_H) put(P, x0 + x, y0 + y, q[y * W + x] / 255.0f, v);
  sp.unloadFont(); sp.deleteSprite();
}

float hourSecond(const struct tm &t)
{
  static int last = -1; static uint32_t at = 0;
  if(t.tm_sec != last) { last = t.tm_sec; at = millis(); }
  return t.tm_sec + min(0.99f, (millis() - at) / 1000.0f);
}

static bool ringNear(const struct tm &t)   // minuto e hora quase juntos: a hora vai para dentro
{
  const float m = t.tm_min + t.tm_sec / 60.0f, h = t.tm_hour % 12 + m / 60; float d = fabsf(m * 6 - h * 30); if(d > 180) d = 360 - d; return d < 24;
}
static void ringPlanes(const struct tm &t)
{
  const float s = t.tm_sec / 10 * 10, m = t.tm_min + s / 60, h = t.tm_hour % 12 + m / 60, am = m * 6, ah = h * 30, rh = ringNear(t) ? 98 : 144;
  for(int y = 0; y < LCD_H; y++) for(int x = 0; x < LCD_W; x++)
  {
    const float dx = x + 0.5f - 180, dy = y + 0.5f - 180, d2 = dx * dx + dy * dy; if(d2 < 160 * 160 || d2 > 180 * 180) continue;
    const float d = fabsf(sqrtf(d2) - 170); const int i = y * LCD_W + x;
    S[i] = (uint8_t)(118 * constrain(7 - d, 0.0f, 1.0f)); float a = 56 * constrain(2 - d, 0.0f, 1.0f);
    float g = atan2f(dx, -dy) * RAD_TO_DEG; if(g < 0) g += 360;
    const float over = g <= am ? 0 : min(g - am, 360 - g) * DEG_TO_RAD * 170;   // distancia ate a ponta (arredondada)
    const float e = over > 0 ? sqrtf(over * over + d * d) : d; a = max(a, 255 * constrain(3.5f - e, 0.0f, 1.0f)); A[i] = (uint8_t)a;
  }
  char b[8]; float x, y;
  auto shade = [&](float cx, float cy, float r) { for(int k = 0; k < 7; k++) { const float q = r + 8 - k; for(int yy = max(0, (int)(cy - q)); yy <= min(LCD_H - 1, (int)(cy + q)); yy++) for(int xx = max(0, (int)(cx - q)); xx <= min(LCD_W - 1, (int)(cx + q)); xx++) if(hypotf(xx + 0.5f - cx, yy + 0.5f - cy) < q) { uint8_t &d = S[yy * LCD_W + xx]; d = d + (235 - d) * 0.13f; } } };
  gfxPt(180, 180, 142, am, x, y); shade(x, y + 1, 17); disc(S, x, y, 17, 212); disc(A, x, y, 17.8f, 255); disc(A, x, y, 16.2f, 0);
  snprintf(b, sizeof(b), "%02d", t.tm_min); inkText(A, b, x, y + 1, FxHead18, 255);
  gfxPt(180, 180, rh, ah, x, y); shade(x, y + 1, 23); disc(S, x, y, 22, 235); disc(A, x, y, 23, 255);
  snprintf(b, sizeof(b), "%d", t.tm_hour); inkText(A, b, x, y + 1, FxR26, 0);
  bx0 = by0 = 0; bx1 = LCD_W - 1; by1 = LCD_H - 1;
}

static bool build(const Spot &q, const struct tm &t)
{
  const size_t N = LCD_W * LCD_H;
  if(!A) A = (uint8_t *)heap_caps_malloc(N, MALLOC_CAP_SPIRAM);
  if(!S) S = (uint8_t *)heap_caps_malloc(N, MALLOC_CAP_SPIRAM);
  if(!A || !S || !packFind(SH[0].name, nullptr)) return false;
  memset(A, 0, N); memset(S, 0, N); bx0 = by0 = 999; bx1 = by1 = -1;
  char H[4], M[4], hm[8]; snprintf(H, sizeof(H), "%02d", t.tm_hour); snprintf(M, sizeof(M), "%02d", t.tm_min); snprintf(hm, sizeof(hm), "%s:%s", H, M);
  const float x = q.x, y = q.y, z = q.z, ez = q.ez, up = q.ey - ez * 0.43f, dn = q.ey + ez * 0.43f; float blur = max(6.0f, z * 0.22f);
  switch(feat.hModel)
  {
    case HM_BOLD: centered(S_BOLD, hm, x, y, z < 48 ? z : z * 1.04f, -1); break;
    case HM_CLASSIC: centered(S_CLASSIC, hm, x, y > 200 ? y - z * 0.11f : y, z * 1.16f); break;   // os rabichos do 3, 4, 5, 7 e 9 descem
    case HM_DIGITAL: { const float s = z * (z < 40 ? 0.74f : 0.80f); centered(S_DIGITAL, hm, x + s * 0.09f, y - z * 0.03f, s); break; }
    case HM_DUO: { const float a = runWidth(SH[S_BOLD], H, z), b = runWidth(SH[S_THIN], M, z), e = z * 0.12f, X = x - (a + b + e) / 2; run(S_BOLD, H, X, y, z); run(S_THIN, M, X + a + e, y, z); break; }
    case HM_STACK: centered(S_BOLD, H, q.ex, up, ez, -1); centered(S_THIN, M, q.ex, dn, ez, -1); blur = ez * 0.2f; break;
    case HM_OUTLINE: centered(S_BOLD, H, q.ex, up, ez); centered(S_LINE, M, q.ex, dn, ez); blur = ez * 0.14f; break;
    case HM_RING: ringPlanes(t); return true;
    default: centered(S_THIN, hm, x, y, z); break;
  }
  if(bx1 < 0) return false;
  soften(constrain((int)lroundf(blur * 0.55f), 2, 14), 105, 1);
  return true;
}

// ---- Por extenso ----
static const char *const PT_H[12] = {"zero","uma","duas","três","quatro","cinco","seis","sete","oito","nove","dez","onze"};
static const char *const PT_U[20] = {"zero","um","dois","três","quatro","cinco","seis","sete","oito","nove","dez","onze","doze","treze","quatorze","quinze","dezesseis","dezessete","dezoito","dezenove"};
static const char *const PT_D[6] = {"","","vinte","trinta","quarenta","cinquenta"};
static const char *const EN_U[20] = {"zero","one","two","three","four","five","six","seven","eight","nine","ten","eleven","twelve","thirteen","fourteen","fifteen","sixteen","seventeen","eighteen","nineteen"};
static const char *const EN_D[6] = {"","","twenty","thirty","forty","fifty"};
static const char *const ES_H[12] = {"","la una","las dos","las tres","las cuatro","las cinco","las seis","las siete","las ocho","las nueve","las diez","las once"};
static const char *const ES_U[30] = {"cero","uno","dos","tres","cuatro","cinco","seis","siete","ocho","nueve","diez","once","doce","trece","catorce","quince","dieciséis","diecisiete","dieciocho","diecinueve",
  "veinte","veintiuno","veintidós","veintitrés","veinticuatro","veinticinco","veintiséis","veintisiete","veintiocho","veintinueve"};
static const char *const ES_D[6] = {"","","veinte","treinta","cuarenta","cincuenta"};

void hourWords(char *a, size_t na, char *b, size_t nb, int h, int m)
{
  const int d = m / 10, u = m % 10;
  if(uiLang == LANG_EN)
  {
    strlcpy(a, m == 0 && h == 0 ? "midnight" : m == 0 && h == 12 ? "noon" : EN_U[h % 12 ? h % 12 : 12], na);
    if(m == 0) strlcpy(b, h % 12 ? "o'clock" : "on the dot", nb);
    else if(m < 10) snprintf(b, nb, "oh %s", EN_U[m]);
    else if(m < 20) strlcpy(b, EN_U[m], nb);
    else snprintf(b, nb, u ? "%s-%s" : "%s", EN_D[d], EN_U[u]);
  }
  else if(uiLang == LANG_ES)
  {
    strlcpy(a, h == 0 ? "medianoche" : h == 12 ? "mediodía" : ES_H[h % 12], na);
    if(m == 0) strlcpy(b, "en punto", nb); else if(m == 15) strlcpy(b, "y cuarto", nb); else if(m == 30) strlcpy(b, "y media", nb);
    else if(m < 30) snprintf(b, nb, "y %s", ES_U[m]);
    else snprintf(b, nb, u ? "y %s y %s" : "y %s", ES_D[d], ES_U[u]);
  }
  else
  {
    strlcpy(a, h == 0 ? "meia-noite" : h == 12 ? "meio-dia" : PT_H[h % 12], na);
    if(m == 0) strlcpy(b, "em ponto", nb); else if(m == 30) strlcpy(b, h % 12 ? "e meia" : "e trinta", nb);
    else if(m < 20) snprintf(b, nb, "e %s", PT_U[m]);
    else snprintf(b, nb, u ? "e %s e %s" : "e %s", PT_D[d], PT_U[u]);
  }
}

static void drawWords(const Spot &q, const struct tm &t)
{
  char a[24], b[32]; hourWords(a, sizeof(a), b, sizeof(b), t.tm_hour, t.tm_min);
  const uint8_t *F1[4] = {FxR26, FxHead18, FxR15, FxR11}, *F2[4] = {FxLight30, FontSmall, FxR15, FxR11}; static const uint8_t LH[4] = {31, 22, 18, 14};
  int k = 2 - q.big; while(k < 3 && (gfxTextWidth(a, F1[k]) > q.words || gfxTextWidth(b, F2[k]) > q.words)) k++;
  gfxTextShadow(a, q.x, q.wy - LH[k] / 2, F1[k], feat.hColor); gfxTextShadow(b, q.x, q.wy + LH[k] - LH[k] / 2, F2[k], feat.hColor);
}

// ---- Ponteiros ----
static void drawHands(const struct tm &t)
{
  const float s = hourSecond(t), m = t.tm_min + s / 60, h = t.tm_hour % 12 + m / 60; const uint32_t c = feat.hColor;
  for(int i = 0; i < 12; i++) { gfxTick(CX, CY, i % 3 ? 162.5f : 156.5f, 173, i * 30, i % 3 ? 4.5f : 6.5f, 0x000000u, 70); gfxTick(CX, CY, i % 3 ? 164 : 158, 172, i * 30, i % 3 ? 2 : 3.6f, c); }
  auto hand = [&](float deg, float len, float w) {
    float x0, y0, x1, y1; gfxPt(CX, CY, 22, deg, x0, y0); gfxPt(CX, CY, len, deg, x1, y1);
    for(int k = 0; k < 3; k++) gfxSeg(x0 + 1.5f, y0 + 3, x1 + 1.5f, y1 + 3, w / 2 + 3 - k * 1.5f, w / 2 + 3 - k * 1.5f, 0x000000u, 52);
    gfxTick(CX, CY, 0, 24, deg, 2.4f, c); gfxSeg(x0, y0, x1, y1, w / 2, w / 2, c);
    const float a = deg * DEG_TO_RAD, ox = -cosf(a) * w / 4, oy = -sinf(a) * w / 4; gfxSeg(x0 + ox, y0 + oy, x1 + ox, y1 + oy, w / 4 - 0.4f, w / 4 - 0.4f, 0x000000u, 44);   // chanfro
  };
  hand(h * 30, 90, 11); hand(m * 6, 139, 8);
  if(cfg.showSeconds)
  {
    float x0, y0, x1, y1; gfxPt(CX, CY, -30, s * 6, x0, y0); gfxPt(CX, CY, 160, s * 6, x1, y1);
    gfxSeg(x0 + 1, y0 + 3, x1 + 1, y1 + 3, 1.2f, 1.2f, 0x000000u, 90); gfxSeg(x0, y0, x1, y1, 0.9f, 0.9f, 0xFF5A36u);
  }
  gfxDot(CX, CY, 5.5f, 0xFF5A36u); gfxDot(CX, CY, 2, 0xFFFFFFu);
}

bool hourOnRim() { return feat.hModel == HM_HANDS || feat.hModel == HM_RING; }
int hourSubY(int y, const struct tm &t)
{
  if(feat.hModel == HM_HANDS) return min(y, 272);
  if(feat.hModel != HM_RING) return y;
  const float h = t.tm_hour % 12 + t.tm_min / 60.0f; return ringNear(t) && fabsf(h - 6) < 1.8f ? 128 : min(y, 276);   // a bola da hora esta embaixo, por dentro
}

// mode: 1 sombra, 2 tinta, 3 tudo
static void blit(int mode)
{
  uint16_t *buf = (uint16_t *)canvas.getBuffer(); const uint32_t c = feat.hColor; const int fr = (c >> 19) & 31, fg = (c >> 10) & 63, fb = (c >> 3) & 31;
  for(int y = by0; y <= by1; y++)
  {
    const uint8_t *a = A + y * LCD_W, *s = S + y * LCD_W; uint16_t *d = buf + y * LCD_W;
    for(int x = bx0; x <= bx1; x++)
    {
      if(!(x & 3)) while(x + 3 <= bx1 && !*(const uint32_t *)(a + x) && !*(const uint32_t *)(s + x)) x += 4;
      if(x > bx1) break;
      const int sa = mode & 1 ? s[x] : 0, ia = mode & 2 ? a[x] : 0; if(!sa && !ia) continue;
      const uint16_t v = __builtin_bswap16(d[x]); int r = v >> 11, g = (v >> 5) & 63, b = v & 31;
      if(sa) { const int k = 256 - sa; r = r * k >> 8; g = g * k >> 8; b = b * k >> 8; }
      if(ia) { const int k = ia + (ia >> 7); r += ((fr - r) * k + 128) >> 8; g += ((fg - g) * k + 128) >> 8; b += ((fb - b) * k + 128) >> 8; }
      d[x] = __builtin_bswap16((uint16_t)(r << 11 | g << 5 | b));
    }
  }
}

void hourDraw(HourSpot spot, const struct tm &t, bool valid)
{
  const Spot &q = SP[spot];
  if(!valid) { gfxTextShadow("--:--", q.x, q.y, q.z > 70 ? FxClockL : FxR40, feat.hColor); return; }
  if(feat.hModel == HM_WORDS) { drawWords(q, t); return; }
  if(feat.hModel == HM_HANDS) { drawHands(t); return; }
  uint32_t k = gfxHash(gfxHash(gfxHash(7, (int)spot), feat.hModel), t.tm_hour * 60 + t.tm_min);
  if(feat.hModel == HM_RING) k = gfxHash(k, t.tm_sec / 10);
  usedAt = millis();
  char b[8]; snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min);
  if(k != key) { key = 0; if(!build(q, t)) { gfxTextShadow(b, q.x, q.y, q.z > 90 ? FxClockXL : q.z > 50 ? FxClockL : FxR40, feat.hColor); return; } key = k; }   // sem pacote novo ou sem memoria
#ifdef R360_SIM
  blit(1); INK_BEGIN(); blit(2); INK_END(b);
#else
  blit(3);
#endif
}

void hourTrim()
{
  if(!A && !S) return;
  if(millis() - usedAt < 5000) return;
  heap_caps_free(A); heap_caps_free(S); A = S = nullptr; key = 0;
}
