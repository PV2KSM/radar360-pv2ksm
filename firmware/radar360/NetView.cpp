#include "NetView.h"
#include "Gfx.h"
#include "Lang.h"
#include "Net.h"
#include "Config.h"
#include "LanScan.h"
#include "Version.h"

static const int N = 90;
static int8_t sig[N]; static int sn = 0; static uint32_t at = 0;

void netViewTick()
{
  if(millis() - at < 1000 || !netConnected()) return;
  at = millis();
  if(sn == N) memmove(sig, sig + 1, N - 1); else sn++;
  sig[sn - 1] = (int8_t)constrain(netRssi(), -100, -20);
}

static void bg() { gfxPhoto("bg_graphite", 0x20262Cu, 0x15191Du, 0x0B0D10u); }

void netViewDraw()
{
  bg();
  const uint32_t SOFT = 0xC4CCD3u, DIM = 0x98A3ADu;
  char b[64];
  if(!netConnected())
  {
    if(netApActive())
    {
      gfxText(T("Setup network","Rede de configuração","Red de configuración"), CX, 92, FontSmall, SOFT);
      gfxTextFit(netApSsid().c_str(), CX, 126, 290, FontBody, 0xFFC061u);
      gfxText(T("open in the browser","abra no navegador","abre en el navegador"), CX, 176, FontSmall, SOFT);
      gfxText("192.168.4.1", CX, 208, FontTitle, 0xFFFFFFu);
      if(configDefaultPassword()) gfxTextFit("admin  ·  radar360", CX, 246, 270, FontSmall, SOFT);
    }
    else gfxText(T("Looking for the network…","Procurando a rede…","Buscando la red…"), CX, 160, FontSmall, SOFT);
    if(netLastError()[0]) gfxWrapRoundCentered(netLastError(), 284, FxR15, 0xFF8A7Au, 19, 2, 40);
    return;
  }
  const int now = netRssi();
  gfxTextFit(netSsid().c_str(), CX, 58, 220, FontSmall, SOFT);
  snprintf(b, sizeof(b), "%d", now); const int w = gfxTextWidth(b, FxClockL);
  gfxText(b, CX - 22, 116, FxClockL, 0xFFFFFFu);
  gfxText("dBm", CX - 22 + w / 2 + 8, 134, FontSmall, SOFT, middle_left);
  const int top = 176, base = 242;   // -30 a -90 dBm
  auto Y = [&](float v) { return top + (-30 - v) / 60.0f * (base - top); };
  for(int v : {-40, -60, -80})
  {
    const int y = (int)Y(v); gfxRule(CX, y, 140, 30);
    snprintf(b, sizeof(b), "%d", v); gfxText(b, CX + 140, y - 7, FxR11, DIM, middle_right);
  }
  if(sn >= 2)
  {
    float y[N]; for(int i = 0; i < sn; i++) y[i] = Y(sig[i]);
    gfxGraph(y, sn, CX + 110 - (sn - 1) * 2.8f, CX + 110, base + 6, now > -70 ? 0x7FD6B4u : 0xFFC061u, 60, 1);
  }
  gfxText(netIp().c_str(), CX, 268, FontBody, 0xFFFFFFu);
  snprintf(b, sizeof(b), "%s.local", cfg.host); gfxTextFit(b, CX, 294, 210, FontSmall, SOFT);
  snprintf(b, sizeof(b), "v%s", FW_VERSION); gfxText(b, CX, 319, FxR15, DIM);
}

void netViewDevices(int sel)
{
  static LanDev d[48];
  bg();
  const int n = lanList(d, 48), vis = 5; char b[48];
  if(lanScanning()) snprintf(b, sizeof(b), T("searching… %d%%","procurando… %d%%","buscando… %d%%"), lanProgress());
  else snprintf(b, sizeof(b), n == 1 ? T("%d device","%d aparelho","%d equipo") : T("%d devices online","%d aparelhos na rede","%d equipos en la red"), n);
  gfxTextFit(b, CX, 50, 200, FontSmall, 0xC4CCD3u);
  // sem botoes de rolagem no aparelho: a lista anda sozinha de 5 em 5
  const int pages = max(1, (n + vis - 1) / vis), first = sel > 0 ? constrain(sel, 0, max(0, n - vis)) : (int)(millis() / 6000 % pages) * vis;
  for(int i = 0; i < vis && first + i < n; i++)
  {
    const LanDev &x = d[first + i]; const int y = 96 + i * 46, dy = abs(y - CY) + 16, hw = min(142, (int)sqrtf(174.0f * 174 - dy * dy) - 6);
    if(i) gfxRule(CX, y - 23, min(hw, gfxRoundHalfWidth(y - 23, 18)), 42);
    gfxTextFit(x.name[0] ? x.name : x.vendor ? x.vendor : T("Unnamed","Sem nome","Sin nombre"), CX - hw, y - 9, 2 * hw, FontSmall, 0xFFFFFFu, middle_left);
    snprintf(b, sizeof(b), "%u.%u.%u.%u%s%s", x.ip[0], x.ip[1], x.ip[2], x.ip[3], x.name[0] && x.vendor ? "  ·  " : "", x.name[0] && x.vendor ? x.vendor : "");
    gfxTextFit(b, CX - hw, y + 11, 2 * hw, FxR15, 0x98A3ADu, middle_left);
  }
  if(!n && !lanScanning()) gfxText(T("None found","Nenhum encontrado","Ninguno"), CX, CY, FontBody, 0xC4CCD3u);
  if(pages > 1) for(int i = 0; i < min(pages, 10); i++) gfxDot(CX - (min(pages, 10) - 1) * 6 + i * 12, 330, 2.6f, 0xFFFFFFu, i == first / vis ? 255 : 90);
}

void gfxQrPage(const char *data, const char *title, const char *line)
{
  canvas.fillScreen(0xFFFFFFu);
  const int size = 200, x = CX - size / 2, y = 76;
  canvas.qrcode(data, x, y, size, 3);
  gfxTextFit(title, CX, 48, 210, FontBody, 0x14171Bu);
  gfxTextFit(line, CX, 304, 200, FontSmall, 0x3A4046u);
}

// ---- Senha nova: codigo para digitar no painel ----
void codeDraw(const char *c, uint32_t left)
{
  canvas.fillScreen(0x140F0Cu);
  gfxArc(CX, CY, 166, 172, 0, 359.99f, 0x3A2C22u, 255);
  if(left) gfxArc(CX, CY, 166, 172, 0, min(359.99f, left * 1.2f), 0xF2A66Au, 255);
  gfxText(T("New password","Senha nova","Contraseña nueva"), CX, 96, FontBody, 0xF5EFE9u);
  for(int i = 0; i < 6 && c[i]; i++)   // dois grupos de tres, cada numero na sua casa
  {
    const char s[2] = {c[i], 0}; const int x = CX - 113 + i * 41 + (i > 2 ? 21 : 0);
    gfxText(s, x, 166, FontTitle, 0xF2A66Au);
    canvas.fillSmoothRoundRect(x - 15, 189, 30, 3, 1, 0x5A4A3Eu);
  }
  gfxTextFit(T("Type this code on the panel,","Digite este código no painel,","Escribe este código en el panel,"), CX, 224, 284, FontSmall, 0xC9BDB2u);
  gfxTextFit(T("in \"Forgot my password\"","em \"Esqueci a senha\"","en \"Olvidé la contraseña\""), CX, 246, 272, FontSmall, 0xC9BDB2u);
  char b[24]; snprintf(b, sizeof(b), "%lu:%02lu", (unsigned long)(left / 60), (unsigned long)(left % 60));
  gfxText(b, CX, 288, FontBody, 0xF5EFE9u);
}

// Enquanto segura: diz o que vai acontecer e quanto falta
void codeHintDraw(uint32_t held, uint32_t total)
{
  if(held > total) held = total;
  char b[64]; snprintf(b, sizeof(b), T("New password in %lu s","Senha nova em %lu s","Contraseña nueva en %lu s"), (unsigned long)((total - held + 999) / 1000));
  const int w = min(300, gfxTextWidth(b, FontBody) + 44);
  canvas.fillSmoothRoundRect(CX - w / 2, CY - 25, w, 50, 25, 0x2B211Au);
  canvas.drawRoundRect(CX - w / 2, CY - 25, w, 50, 25, 0xF2A66Au);
  gfxTextFit(b, CX, CY, w - 26, FontBody, 0xF5EFE9u);
  gfxArc(CX, CY, 172, 177, 0, 0.1f + held * 359.8f / total, 0xF2A66Au, 255);
}
