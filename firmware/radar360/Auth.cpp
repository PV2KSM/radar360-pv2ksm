#include "Auth.h"
#include "Config.h"
#include <Preferences.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <mbedtls/sha256.h>

#define SESSIONS 8
#define NONCES 8
#define REC 33   // uma sessao na memoria: "manter conectado" + resumo
static const char *COOKIE = "r360=";
static const uint32_t IDLE_MS = 12UL * 3600 * 1000;   // sem "manter conectado": cai depois de 12 h parada
static const uint32_t NONCE_MS = 120000, CODE_MS = 300000;

struct Session { uint8_t hash[32]; bool used, keep; uint32_t seen; };   // guarda so o resumo: ler a memoria flash nao da acesso
struct Nonce { char v[33]; uint32_t at; };
static Session ses[SESSIONS];
static Nonce nonces[NONCES];
static int nonceNext = 0;
static uint8_t fails = 0;
static uint32_t lockUntil = 0;
static char code[7] = "";
static uint32_t codeAt = 0;
static uint8_t codeFails = 0;
static SemaphoreHandle_t mtx;
struct Lock { Lock() { xSemaphoreTake(mtx, portMAX_DELAY); } ~Lock() { xSemaphoreGive(mtx); } };

static void sha(const char *t, size_t n, uint8_t out[32]) { mbedtls_sha256((const unsigned char *)t, n, out, 0); }
static void hex(const uint8_t *b, size_t n, char *out) { for(size_t i = 0; i < n; i++) sprintf(out + i * 2, "%02x", b[i]); }
static void randomHex(char out[33]) { uint8_t r[16]; esp_fill_random(r, sizeof(r)); hex(r, sizeof(r), out); }
static bool same(const char *a, const char *b, size_t n) { uint8_t d = 0; for(size_t i = 0; i < n; i++) d |= a[i] ^ b[i]; return !d; }

static void store()
{
  uint8_t b[SESSIONS * REC]; int n = 0;
  for(const auto &s : ses) if(s.used) { b[n * REC] = s.keep; memcpy(b + n * REC + 1, s.hash, 32); n++; }
  Preferences p;
  if(!p.begin("r360auth", false)) return;
  if(n) p.putBytes("s", b, n * REC); else p.remove("s");
  p.end();
}

void authBegin()
{
  mtx = xSemaphoreCreateMutex();
  Preferences p;
  if(!p.begin("r360auth", true)) return;   // primeira vez: ainda nao existe
  uint8_t b[SESSIONS * REC];
  const size_t n = p.getBytesLength("s");
  if(n && n <= sizeof(b) && n % REC == 0 && p.getBytes("s", b, n) == n)
    for(size_t i = 0; i < n / REC; i++) { ses[i].keep = b[i * REC]; memcpy(ses[i].hash, b + i * REC + 1, 32); ses[i].used = true; ses[i].seen = millis(); }
  p.end();
}

String authNonce()
{
  Lock l;
  Nonce &n = nonces[nonceNext]; nonceNext = (nonceNext + 1) % NONCES;
  randomHex(n.v); n.at = millis();
  return n.v;
}

uint32_t authWaitSecs()
{
  Lock l;
  if(!lockUntil) return 0;
  const int32_t d = (int32_t)(lockUntil - millis());
  if(d <= 0) { lockUntil = 0; return 0; }
  return d / 1000 + 1;
}

static String openSession(bool keep)
{
  char t[33]; randomHex(t);
  int k = -1;
  for(int i = 0; i < SESSIONS && k < 0; i++) if(!ses[i].used || (!ses[i].keep && millis() - ses[i].seen > IDLE_MS)) k = i;
  if(k < 0) { k = 0; for(int i = 1; i < SESSIONS; i++) if((int32_t)(ses[i].seen - ses[k].seen) < 0) k = i; }   // cheio: sai a mais parada
  sha(t, 32, ses[k].hash); ses[k].used = true; ses[k].keep = keep; ses[k].seen = millis();
  store();   // todas ficam guardadas: atualizar ou reiniciar o aparelho nao derruba ninguem
  return t;
}

String authOpen(bool keep) { Lock l; return openSession(keep); }

String authLogin(const char *user, const char *nonce, const char *resp, bool keep)
{
  if(authWaitSecs()) return "";
  Lock l;
  bool ok = false;
  if(strlen(nonce) == 32 && strlen(resp) == 64)
    for(auto &n : nonces) if(n.v[0] && !strcmp(n.v, nonce))
    {
      if(millis() - n.at < NONCE_MS)
      {
        const String t = String(n.v) + ":" + cfg.webUser + ":" + cfg.webPass;
        uint8_t h[32]; char want[65]; sha(t.c_str(), t.length(), h); hex(h, 32, want);
        ok = same(want, resp, 64) && !strcmp(user, cfg.webUser);
      }
      n.v[0] = 0;   // vale uma vez so
    }
  if(ok) { fails = 0; return openSession(keep); }
  if(++fails >= 5) { lockUntil = (millis() + min(300000UL, 30000UL << min(4, fails - 5))) | 1; }   // 30 s, 1 min, 2 min... ate 5 min
  return "";
}

// Acha a sessao do cabecalho Cookie; -1 = nenhuma
static int find(const String &c)
{
  int p = c.indexOf(COOKIE);
  while(p > 0 && c[p - 1] != ' ' && c[p - 1] != ';') p = c.indexOf(COOKIE, p + 1);
  if(p < 0 || (int)c.length() < p + 5 + 32) return -1;
  uint8_t h[32]; sha(c.c_str() + p + 5, 32, h);
  for(int i = 0; i < SESSIONS; i++)
    if(ses[i].used && same((const char *)ses[i].hash, (const char *)h, 32))
    {
      if(!ses[i].keep && millis() - ses[i].seen > IDLE_MS) { ses[i].used = false; return -1; }
      ses[i].seen = millis();
      return i;
    }
  return -1;
}

bool authCookie(const String &c) { if(!c.length()) return false; Lock l; return find(c) >= 0; }
void authClose(const String &c) { Lock l; const int i = find(c); if(i >= 0) { ses[i].used = false; store(); } }
void authCloseOthers(const String &c) { Lock l; const int k = find(c); for(int i = 0; i < SESSIONS; i++) if(i != k) ses[i].used = false; store(); }
int authCount() { Lock l; int n = 0; for(const auto &s : ses) if(s.used && (s.keep || millis() - s.seen < IDLE_MS)) n++; return n; }

// ---- Codigo do botao ----
void authCodeNew()
{
  Lock l;
  snprintf(code, sizeof(code), "%06lu", (unsigned long)(esp_random() % 1000000UL));
  codeAt = millis(); codeFails = 0;
}

void authCodeCancel() { Lock l; code[0] = 0; }

bool authCodeText(char *out, size_t n, uint32_t *left)
{
  Lock l;
  if(code[0] && millis() - codeAt >= CODE_MS) code[0] = 0;
  if(!code[0]) return false;
  strlcpy(out, code, n); *left = (CODE_MS - (millis() - codeAt) + 999) / 1000;
  return true;
}

int authCodeCheck(const char *c)
{
  Lock l;
  if(!code[0] || millis() - codeAt >= CODE_MS) { code[0] = 0; return -1; }
  if(strlen(c) == 6 && same(c, code, 6)) { code[0] = 0; fails = 0; lockUntil = 0; return 1; }
  if(++codeFails >= 5) code[0] = 0;   // cinco erros: precisa pedir outro no aparelho
  return 0;
}
