#include "Flights.h"
#include "Lang.h"
#include "Gfx.h"
#include "Feat.h"
#include "Http.h"
#include "Json.h"
#include "MapImg.h"
#include "Net.h"
#include "Ui.h"
#include "Crash.h"
#include "Pack.h"
#include <math.h>
#include <sys/time.h>

#define MAX_PLANES 40
static const int R_PX = 160;   // raio do radar na tela

struct Plane
{
  char hex[8], call[10], type[6], reg[12], sq[6];
  double lat, lon;
  int32_t alt;      // pes (-1 = no solo)
  float gs, track;  // nos, graus
  int16_t vrate;    // pes/min
  float distKm, brg;
  int8_t cat;       // AcCat
  double posAt;     // quando a posicao foi medida (epoch, s)
  uint8_t miss;     // buscas seguidas sem aparecer (modo "as duas")
  uint8_t src;      // 1 = adsb.fi, 2 = adsb.lol
};

// saude das fontes (modo "as duas" alterna entre elas)
static const char *const SRC_NAME[2] = {"adsb.fi", "adsb.lol"};
static uint32_t srcOkAt[2] = {0, 0};
static char srcErr[2][40] = {"", ""};
static uint8_t nextSrc = 0;

static SemaphoreHandle_t mtx;
static Plane planes[MAX_PLANES];
static int planeCount = 0;
static uint32_t lastFetch = 0;
static time_t dataTime = 0;
static char status[64] = "";

static uint16_t *mapImg = nullptr;     // 360x360 pronto
static volatile bool mapReady = false;
static uint32_t mapGen = 0;            // featGen usado no mapa atual
static volatile uint8_t mapView = VIEW_DARK;   // estilo (ja resolvido) do mapa atual
static uint32_t mapTryAt = 0;
static uint32_t mapStamp = 0;          // muda quando a imagem do mapa muda (camada parada)

static bool inDetail = false;
static char selHex[8] = "";
static volatile bool opened = false;

// Rota (adsbdb)
struct Route { char call[10]; char from[8], to[8], fromCity[28], toCity[28], airline[32]; float fLat, fLon, tLat, tLon; bool ok, pos, fail; uint32_t at; };
#define ROUTES 48
static Route *routes = nullptr;        // PSRAM: rotas ja consultadas (as do mapa e as da ficha)
static uint32_t routeBgAt = 0;         // rota para o mapa: uma consulta por vez, sem pressa
static char routeWanted[10] = "", routeHome[10] = "";

static void lock() { xSemaphoreTake(mtx, portMAX_DELAY); }
static void unlock() { xSemaphoreGive(mtx); }

static Route *routeFind(const char *call)   // com a trava fechada
{
  if(routes && call[0]) for(int i = 0; i < ROUTES; i++) if(!strcmp(routes[i].call, call)) return &routes[i];
  return nullptr;
}
// Vale 6 h (o mesmo numero de voo faz outra rota no dia seguinte); consulta que falhou tenta de novo em 5 min
static bool routeFresh(const Route *r) { return r && millis() - r->at < (r->fail ? 300000UL : 6 * 3600000UL); }
// "GRU>CNF" para o rotulo do mapa; vazio se nao sabe
static void routeLabel(const Plane &p, char *b, size_t n)
{
  b[0] = 0;
  if(!feat.fRoute) return;
  const Route *r = routeFind(p.call);
  if(r && r->ok) snprintf(b, n, "%s>%s", r->from, r->to);
}

// ---- Nomes de modelos (codigos ICAO mais comuns) ----
struct TypeName { const char *code, *name; };
static const TypeName TYPES[] = {
  {"A19N","Airbus A319neo"},{"A20N","Airbus A320neo"},{"A21N","Airbus A321neo"},{"A318","Airbus A318"},{"A319","Airbus A319"},
  {"A320","Airbus A320"},{"A321","Airbus A321"},{"A332","Airbus A330-200"},{"A333","Airbus A330-300"},{"A338","Airbus A330-800"},
  {"A339","Airbus A330-900"},{"A343","Airbus A340-300"},{"A346","Airbus A340-600"},{"A359","Airbus A350-900"},{"A35K","Airbus A350-1000"},
  {"A388","Airbus A380"},{"BCS1","Airbus A220-100"},{"BCS3","Airbus A220-300"},{"A400","Airbus A400M"},
  {"B712","Boeing 717"},{"B733","Boeing 737-300"},{"B734","Boeing 737-400"},{"B735","Boeing 737-500"},{"B736","Boeing 737-600"},
  {"B737","Boeing 737-700"},{"B738","Boeing 737-800"},{"B739","Boeing 737-900"},{"B37M","Boeing 737 MAX 7"},{"B38M","Boeing 737 MAX 8"},
  {"B39M","Boeing 737 MAX 9"},{"B3XM","Boeing 737 MAX 10"},{"B744","Boeing 747-400"},{"B748","Boeing 747-8"},{"B752","Boeing 757-200"},
  {"B753","Boeing 757-300"},{"B762","Boeing 767-200"},{"B763","Boeing 767-300"},{"B764","Boeing 767-400"},{"B772","Boeing 777-200"},
  {"B77L","Boeing 777-200LR"},{"B773","Boeing 777-300"},{"B77W","Boeing 777-300ER"},{"B778","Boeing 777-8"},{"B779","Boeing 777-9"},
  {"B788","Boeing 787-8"},{"B789","Boeing 787-9"},{"B78X","Boeing 787-10"},{"E170","Embraer 170"},{"E175","Embraer 175"},
  {"E190","Embraer 190"},{"E195","Embraer 195"},{"E290","Embraer E190-E2"},{"E295","Embraer E195-E2"},{"E145","Embraer ERJ-145"},
  {"E135","Embraer ERJ-135"},{"E50P","Embraer Phenom 100"},{"E55P","Embraer Phenom 300"},{"E545","Embraer Legacy 450"},{"E550","Embraer Legacy 500"},
  {"E35L","Embraer Legacy 600"},{"E120","Embraer Brasília"},{"E110","Embraer Bandeirante"},{"E314","Embraer Super Tucano"},{"E2RR","Embraer C-390"},
  {"C390","Embraer C-390"},{"AT43","ATR 42-300"},{"AT45","ATR 42-500"},{"AT46","ATR 42-600"},{"AT72","ATR 72"},{"AT75","ATR 72-500"},
  {"AT76","ATR 72-600"},{"DH8D","Dash 8 Q400"},{"CRJ2","Bombardier CRJ200"},{"CRJ7","Bombardier CRJ700"},{"CRJ9","Bombardier CRJ900"},
  {"CL30","Challenger 300"},{"CL35","Challenger 350"},{"CL60","Challenger 600"},{"GL5T","Global 5000"},{"GLEX","Global Express"},
  {"GL7T","Global 7500"},{"GLF4","Gulfstream IV"},{"GLF5","Gulfstream V"},{"GLF6","Gulfstream G650"},{"G280","Gulfstream G280"},
  {"LJ35","Learjet 35"},{"LJ45","Learjet 45"},{"LJ60","Learjet 60"},{"LJ75","Learjet 75"},{"C25A","Citation CJ2"},{"C25B","Citation CJ3"},
  {"C25C","Citation CJ4"},{"C510","Citation Mustang"},{"C525","CitationJet"},{"C550","Citation II"},{"C560","Citation V"},{"C56X","Citation Excel"},
  {"C680","Citation Sovereign"},{"C68A","Citation Latitude"},{"C700","Citation Longitude"},{"F2TH","Falcon 2000"},{"F900","Falcon 900"},
  {"FA7X","Falcon 7X"},{"FA8X","Falcon 8X"},{"H25B","Hawker 800"},{"PC12","Pilatus PC-12"},{"PC24","Pilatus PC-24"},{"C208","Cessna Caravan"},
  {"C172","Cessna 172"},{"C182","Cessna 182"},{"C152","Cessna 152"},{"C210","Cessna 210"},{"P28A","Piper Cherokee"},{"PA34","Piper Seneca"},
  {"PA46","Piper Malibu"},{"BE20","King Air 200"},{"BE30","King Air 300"},{"BE35","Bonanza"},{"BE36","Bonanza A36"},{"BE58","Baron"},
  {"B350","King Air 350"},{"BE9L","King Air 90"},{"TBM7","TBM 700"},{"TBM8","TBM 850"},{"TBM9","TBM 900"},{"SR22","Cirrus SR22"},
  {"SF50","Cirrus Vision Jet"},{"DA42","Diamond DA42"},{"DA40","Diamond DA40"},{"AS50","Helibras Esquilo"},{"EC35","Airbus H135"},
  {"EC45","Airbus H145"},{"EC30","Airbus H130"},{"EC55","Airbus H155"},{"EC25","Airbus H225"},{"AS65","Dauphin"},{"S76","Sikorsky S-76"},
  {"R44","Robinson R44"},{"R66","Robinson R66"},{"B06","Bell 206"},{"B407","Bell 407"},{"B412","Bell 412"},{"B429","Bell 429"},
  {"A109","AW109"},{"A139","AW139"},{"A169","AW169"},{"H60","Black Hawk"},{"C130","Hercules C-130"},{"C30J","Hercules C-130J"},
  {"K35R","KC-135"},{"A30B","Airbus A300"},{"A306","Airbus A300-600"},{"A310","Airbus A310"},{"MD11","MD-11"},{"B190","Beech 1900"},
  {"SW4","Metro"},{"JS41","Jetstream 41"},{"D328","Dornier 328"},{"F100","Fokker 100"},{"F70","Fokker 70"},{"AN12","Antonov An-12"},
  {"AN26","Antonov An-26"},{"A124","Antonov An-124"},{"IL76","Ilyushin Il-76"},{"GA8","Airvan"},
};

static const char *typeName(const char *code)
{
  for(const auto &t : TYPES) if(!strcmp(t.code, code)) return t.name;
  return code;
}

// ---- Categorias (silhuetas) ----
enum AcCat : int8_t { CAT_WIDE = 0, CAT_NARROW, CAT_REGIONAL, CAT_TURBOPROP, CAT_BIZJET, CAT_LIGHT, CAT_HELI };
static const char *const CAT_NAMES[3][7] = {
  {"Widebody","Narrowbody","Regional","Turboprop","Business jet","Light","Helicopter"},
  {"Widebody","Narrowbody","Regional","Turboélice","Executivo","Leve","Helicóptero"},
  {"Fuselaje ancho","Fuselaje estrecho","Regional","Turbohélice","Ejecutivo","Ligero","Helicóptero"}};
static const uint32_t CAT_COL[] = {0xFF8FB1u, 0x5FFFD2u, 0x7FD8FFu, 0xFFC857u, 0xC7A6FFu, 0xB8F27Cu, 0xFF9F5Au};
static const uint32_t CAT_COL_BRIGHT[] = {0xC2185Bu, 0x00806Au, 0x1F5FBFu, 0xB86200u, 0x6A3FC2u, 0x4E8A12u, 0xC2550Au};

struct CatRule { const char *p; int8_t c; };
// Primeira regra que casa vence (exatas antes dos prefixos curtos)
static const CatRule RULES[] = {
  {"A318",1},{"A319",1},{"A320",1},{"A321",1},{"A19N",1},{"A20N",1},{"A21N",1},{"A124",0},{"A400",3},{"A30",0},{"A310",0},
  {"A33",0},{"A34",0},{"A35",0},{"A38",0},{"A1",6},{"AW",6},{"AS3",6},{"AS5",6},{"AS6",6},{"AT",3},{"AN12",3},{"AN26",3},{"AA5",5},
  {"B37M",1},{"B38M",1},{"B39M",1},{"B3XM",1},{"B71",1},{"B72",1},{"B73",1},{"B75",1},{"B74",0},{"B76",0},{"B77",0},{"B78",0},
  {"B06",6},{"B407",6},{"B412",6},{"B429",6},{"B505",6},{"BK17",6},{"B350",3},{"B190",3},{"BE20",3},{"BE30",3},{"BE9",3},{"BE",5},
  {"BCS",1},{"BA46",2},{"C919",1},{"C17",0},{"C130",3},{"C30J",3},{"C208",3},{"C212",3},{"C295",3},{"CN35",3},{"C25",4},{"C5",4},
  {"C6",4},{"C7",4},{"C1",5},{"C2",5},{"C3",5},{"C4",5},{"CRJ",2},{"CL",4},{"D328",3},{"DH8",3},{"DHC",3},{"DA4",5},{"DA2",5},
  {"E35L",4},{"E5",4},{"E110",3},{"E120",3},{"E314",3},{"E1",2},{"E2",2},{"E7",2},{"EC",6},{"EA50",4},{"F100",2},{"F70",2},{"F2TH",4},
  {"F900",4},{"FA",4},{"G2",4},{"G1",4},{"GL",4},{"H25",4},{"H60",6},{"H1",6},{"HDJT",4},{"IL",0},{"JS4",3},{"L410",3},{"LJ",4},
  {"M20",5},{"MD11",0},{"MD8",1},{"MD9",1},{"MI",6},{"P46T",3},{"P28",5},{"PA",5},{"PC12",3},{"PC24",4},{"PC",3},{"PRM1",4},
  {"R22",6},{"R44",6},{"R66",6},{"RJ",2},{"RV",5},{"S76",6},{"S92",6},{"SF50",4},{"SF34",3},{"SR2",5},{"SU95",2},{"SW4",3},{"TBM",3},{"UH1",6},
};

static int8_t acCat(const char *type, const char *adsb, int32_t alt, float gs)
{
  if(type && type[0])
    for(const auto &r : RULES) if(!strncmp(type, r.p, strlen(r.p))) return r.c;
  if(adsb && adsb[0] == 'A')
    switch(adsb[1]) { case '7': return CAT_HELI; case '5': return CAT_WIDE; case '4': case '3': return CAT_NARROW; case '2': return CAT_BIZJET; case '1': return CAT_LIGHT; }
  if(adsb && adsb[0] == 'B') return CAT_LIGHT;   // planadores, balões
  if(alt >= 0 && alt < 10000 && gs > 0 && gs < 160) return CAT_LIGHT;
  return CAT_NARROW;
}

// ---- Unidades ----
static void fmtAlt(char *b, size_t n, int32_t ft)
{
  if(ft < 0) { snprintf(b, n, T("ground","solo","en tierra")); return; }
  if(feat.fAltU == 0) { if(ft >= 18000) snprintf(b, n, "FL%03ld", (long)((ft + 50) / 100)); else snprintf(b, n, "%ld ft", (long)ft); }
  else
  {
    long m = lround(ft * 0.3048);
    if(m >= 1000) snprintf(b, n, "%ld.%03ld m", m / 1000, m % 1000); else snprintf(b, n, "%ld m", m);
  }
}
static void fmtSpeed(char *b, size_t n, float kt)
{
  if(feat.fSpdU == 0) snprintf(b, n, "%d kt", (int)lroundf(kt));
  else if(feat.fSpdU == 2) snprintf(b, n, "%d mph", (int)lroundf(kt * 1.15078f));
  else snprintf(b, n, "%d km/h", (int)lroundf(kt * 1.852f));
}
static void fmtDist(char *b, size_t n, float km)
{
  const float v = feat.fDistU == 0 ? km / 1.852f : feat.fDistU == 2 ? km / 1.609344f : km;
  const char *u = feat.fDistU == 0 ? "nm" : feat.fDistU == 2 ? "mi" : "km";
  snprintf(b, n, v < 10 ? "%.1f %s" : "%.0f %s", v, u);
  if(uiLang != LANG_EN) for(char *c = b; *c; c++) if(*c == '.') *c = ',';
}
static const char *compass(float deg)
{
  static const char *const N[3][8] = {{"N", "NE", "E", "SE", "S", "SW", "W", "NW"}, {"N", "NE", "L", "SE", "S", "SO", "O", "NO"}, {"N", "NE", "E", "SE", "S", "SO", "O", "NO"}};
  return N[uiLang][((int)lroundf(deg / 45.0f)) & 7];
}

// ---- Geometria ----
static void distBrg(double lat0, double lon0, double lat1, double lon1, float &km, float &brg)
{
  const double p0 = lat0 * M_PI / 180, p1 = lat1 * M_PI / 180, dl = (lon1 - lon0) * M_PI / 180;
  const double x = dl * cos((p0 + p1) / 2), y = p1 - p0;
  km = (float)(sqrt(x * x + y * y) * 6371.0);
  double b = atan2(sin(dl) * cos(p1), cos(p0) * sin(p1) - sin(p0) * cos(p1) * cos(dl)) * 180 / M_PI;
  if(b < 0) b += 360;
  brg = (float)b;
}

// ---- Rede ----
static void parse(HttpBuf &buf, int src, bool merge)
{
  JsonDocument filter;
  JsonObject f = filter["ac"][0].to<JsonObject>();
  for(const char *k : {"hex", "flight", "r", "t", "lat", "lon", "alt_baro", "gs", "track", "baro_rate", "squawk", "category", "seen_pos"}) f[k] = true;
  filter["aircraft"][0] = f;
  filter["now"] = true;
  JsonDocument doc(SpiRamAllocator::instance());
  if(deserializeJson(doc, buf.str(), buf.len, DeserializationOption::Filter(filter)))
  {
    lock(); strlcpy(status, T("Invalid response","Resposta inválida","Respuesta inválida"), sizeof(status)); unlock();
    return;
  }
  double cLat, cLon; featFlightsCenter(cLat, cLon, nullptr);
  JsonArrayConst arr = doc["ac"].is<JsonArrayConst>() ? doc["ac"].as<JsonArrayConst>() : doc["aircraft"].as<JsonArrayConst>();
  double now = doc["now"] | 0.0;
  if(now > 1e11) now /= 1000.0;                 // uma das APIs manda em milissegundos
  if(now < 1.7e9) now = (double)time(nullptr);
  static Plane tmp[MAX_PLANES * 2];
  int n = 0;
  for(JsonObjectConst a : arr)
  {
    if(!a["lat"].is<double>() || !a["lon"].is<double>()) continue;
    Plane p; memset(&p, 0, sizeof(p));
    strlcpy(p.hex, a["hex"] | "", sizeof(p.hex));
    strlcpy(p.call, a["flight"] | "", sizeof(p.call));
    for(int i = strlen(p.call) - 1; i >= 0 && p.call[i] == ' '; i--) p.call[i] = 0;
    strlcpy(p.reg, a["r"] | "", sizeof(p.reg));
    strlcpy(p.type, a["t"] | "", sizeof(p.type));
    strlcpy(p.sq, a["squawk"] | "", sizeof(p.sq));
    p.lat = a["lat"]; p.lon = a["lon"];
    if(a["alt_baro"].is<int>()) p.alt = a["alt_baro"]; else p.alt = -1;
    p.gs = a["gs"] | 0.0f; p.track = a["track"] | 0.0f; p.vrate = a["baro_rate"] | 0;
    if(p.alt < 0 && !feat.fGround) continue;
    if(p.alt >= 0 && (p.alt < feat.fMinAlt || p.alt > feat.fMaxAlt)) continue;
    p.cat = acCat(p.type, a["category"] | "", p.alt, p.gs);
    p.posAt = now - (a["seen_pos"] | 0.0);
    p.src = 1 << src;
    if(!(feat.fTypes & (1 << p.cat))) continue;
    distBrg(cLat, cLon, p.lat, p.lon, p.distKm, p.brg);
    if(p.distKm > feat.fRadiusKm * 1.5f) continue;
    if(n < MAX_PLANES * 2) tmp[n++] = p;
    else
    {
      int far = 0; for(int i = 1; i < n; i++) if(tmp[i].distKm > tmp[far].distKm) far = i;
      if(p.distKm < tmp[far].distKm) tmp[far] = p;
    }
  }
  lock();
  static uint32_t parseGen = 0;
  if(parseGen != featGen) { parseGen = featGen; planeCount = 0; }   // centro/filtros mudaram: nao junta com o antigo
  if(merge)
  {
    // junta com o que ja havia (da outra fonte): o mesmo aviao (hex) fica com a posicao mais recente;
    // quem nao apareceu nesta busca so sai depois de 3 buscas seguidas sem aparecer em nenhuma
    for(int i = 0; i < planeCount; i++) planes[i].miss++;
    for(int k = 0; k < n; k++)
    {
      int j = -1;
      for(int i = 0; i < planeCount; i++) if(!strcmp(planes[i].hex, tmp[k].hex)) { j = i; break; }
      if(j < 0) continue;
      const uint8_t srcs = planes[j].src | tmp[k].src;
      if(tmp[k].posAt >= planes[j].posAt) planes[j] = tmp[k];
      else if(!planes[j].call[0] && tmp[k].call[0]) strlcpy(planes[j].call, tmp[k].call, sizeof(planes[j].call));
      planes[j].miss = 0; planes[j].src = srcs;
      tmp[k].hex[0] = 0;   // ja usado
    }
    int m = 0;
    for(int i = 0; i < planeCount; i++) if(planes[i].miss < 3) planes[m++] = planes[i];
    for(int k = 0; k < n && m < MAX_PLANES; k++) if(tmp[k].hex[0]) planes[m++] = tmp[k];
    // posicao/distancia de quem ficou de outra busca continua valida (mesmo centro)
    std::sort(planes, planes + m, [](const Plane &a, const Plane &b) { return a.distKm < b.distKm; });
    planeCount = min(m, (int)feat.fMax);
  }
  else
  {
    std::sort(tmp, tmp + n, [](const Plane &a, const Plane &b) { return a.distKm < b.distKm; });
    const int keep = min(n, (int)feat.fMax);
    memcpy(planes, tmp, sizeof(Plane) * keep);
    planeCount = keep;
  }
  const int keep = planeCount;
  dataTime = time(nullptr);
  if(keep) status[0] = 0; else strlcpy(status, T("No planes in range","Nenhum avião no raio","Sin aviones en el rango"), sizeof(status));
  unlock();
}

static bool fetchFrom(int src, bool merge)
{
  char url[160];
  double cLat, cLon; featFlightsCenter(cLat, cLon, nullptr);
  const int nm = (int)ceil(feat.fRadiusKm * 1.5 / 1.852);
  if(src == 1) snprintf(url, sizeof(url), "https://api.adsb.lol/v2/point/%.5f/%.5f/%d", cLat, cLon, min(nm, 250));
  else snprintf(url, sizeof(url), "https://opendata.adsb.fi/api/v3/lat/%.5f/lon/%.5f/dist/%d", cLat, cLon, min(nm, 250));
  HttpBuf buf; char err[48];
  crumbWorker(src ? "voos:baixar lol" : "voos:baixar fi");
  const int code = httpGet(url, buf, 640 * 1024, err, sizeof(err), "application/json");
  crumbWorker("voos:json");
  const bool ok = code == 200;
  if(ok) { parse(buf, src, merge); srcOkAt[src] = millis(); srcErr[src][0] = 0; }
  else
  {
    strlcpy(srcErr[src], err, sizeof(srcErr[src]));
    lock();
    if(code == -106) strlcpy(status, T("Searching planes…","Buscando aviões…","Buscando aviones…"), sizeof(status));   // memoria ainda ocupada: tenta no proximo ciclo
    else if(!planeCount) snprintf(status, sizeof(status), T("Flights: %s","Voos: %s","Vuelos: %s"), err);
    unlock();
  }
  crumbWorker("voos:ok");
  buf.release();
  return ok;
}

static void fetchFlights()
{
  if(feat.fSource != 2) { fetchFrom(feat.fSource, false); return; }
  // as duas: alterna; se a da vez falhar, tenta a outra na mesma rodada
  const int s = nextSrc; nextSrc ^= 1;
  if(!fetchFrom(s, true)) fetchFrom(s ^ 1, true);
}

const char *flightsSources(char *b, size_t n)
{
  b[0] = 0;
  for(int s = 0; s < 2; s++)
  {
    if(feat.fSource != 2 && feat.fSource != s) continue;
    const char *st = srcErr[s][0] ? srcErr[s] : srcOkAt[s] ? "ok" : T("waiting","aguardando","esperando");
    char part[64]; snprintf(part, sizeof(part), "%s%s %s", b[0] ? " · " : "", SRC_NAME[s], st);
    strlcat(b, part, n);
  }
  return b;
}

static void fetchRoute(const char *call)
{
  char url[96]; snprintf(url, sizeof(url), "https://api.adsbdb.com/v0/callsign/%s", call);
  HttpBuf buf; char err[40];
  Route r; memset(&r, 0, sizeof(r)); strlcpy(r.call, call, sizeof(r.call)); r.at = millis();
  const int st = httpGet(url, buf, 16 * 1024, err, sizeof(err), "application/json");
  r.fail = st != 200 && st != 404;   // 404 = voo sem rota conhecida: nao adianta insistir
  if(st == 200)
  {
    JsonDocument doc;
    if(!deserializeJson(doc, buf.str(), buf.len))
    {
      JsonObjectConst fr = doc["response"]["flightroute"];
      if(!fr.isNull())
      {
        const char *a = fr["origin"]["iata_code"] | "", *b = fr["destination"]["iata_code"] | "";   // campo sem IATA: usa o ICAO
        strlcpy(r.from, a[0] ? a : fr["origin"]["icao_code"] | "", sizeof(r.from));
        strlcpy(r.to, b[0] ? b : fr["destination"]["icao_code"] | "", sizeof(r.to));
        strlcpy(r.fromCity, fr["origin"]["municipality"] | "", sizeof(r.fromCity));
        strlcpy(r.toCity, fr["destination"]["municipality"] | "", sizeof(r.toCity));
        strlcpy(r.airline, fr["airline"]["name"] | "", sizeof(r.airline));
        r.ok = r.from[0] && r.to[0];
        r.pos = fr["origin"]["latitude"].is<float>() && fr["destination"]["latitude"].is<float>();
        r.fLat = fr["origin"]["latitude"] | 0.0f; r.fLon = fr["origin"]["longitude"] | 0.0f;
        r.tLat = fr["destination"]["latitude"] | 0.0f; r.tLon = fr["destination"]["longitude"] | 0.0f;
      }
    }
  }
  buf.release();
  lock();
  if(!routes) routes = (Route *)heap_caps_calloc(ROUTES, sizeof(Route), MALLOC_CAP_SPIRAM);
  if(routes)
  {
    Route *to = routeFind(r.call);
    if(!to) { to = routes; for(int i = 0; i < ROUTES && to->call[0]; i++) if(!routes[i].call[0] || millis() - routes[i].at > millis() - to->at) to = &routes[i]; }   // livre ou a mais antiga
    *to = r;
  }
  unlock();
}

static void buildMap()
{
  const uint32_t gen = featGen;
  double cLat, cLon; featFlightsCenter(cLat, cLon, nullptr);
  const uint8_t view = featViewNow(feat.fStyle, cLat, cLon);
  const uint8_t style = featMapStyle(view);
  if(style == MAP_NONE) { mapReady = false; mapGen = gen; mapView = view; return; }
  if(!mapImg) mapImg = (uint16_t *)heap_caps_malloc(LCD_W * LCD_H * 2, MALLOC_CAP_SPIRAM);
  if(!mapImg) return;
  MapCanvas mc; char err[64];
  const double mpp = feat.fRadiusKm * 1000.0 / R_PX;
  // 1) Cache da imagem final no flash: mesmo local/zoom/estilo -> carrega na hora, sem baixar nada
  if(mapBaseLoad(cLat, cLon, mpp, style, view, mapImg))
  {
    mapView = view; mapReady = true; mapStamp++; mapGen = gen;
    lock(); status[0] = 0; unlock();
    return;
  }
  crumbWorker("voos:mapa");
  if(mapPrepare(mc, cLat, cLon, mpp, style, err, sizeof(err)))
  {
    mapReady = false;
    crumbWorker("voos:mapa-reduz");
    mapDownsample(mc, (const uint16_t *)mc.big->getBuffer(), mapImg);
    // Radar escuro com OSM: escurece; mapa claro: apaga um pouco para os avioes aparecerem
    if(featMapNeedsDim(view)) mapTint(mapImg, 90, 0x00140Fu);
    else if(view == VIEW_BRIGHT) mapTint(mapImg, 200, 0);
    mapView = view;
    mapReady = true; mapStamp++;
    mapGen = gen;
    mapBaseSave(cLat, cLon, mpp, style, view, mapImg);   // guarda p/ abrir instantaneo na proxima vez
  }
  if(err[0])
  {
    static int fails = 0;
    fails = mapReady ? 0 : fails + 1;
    lock(); strlcpy(status, fails < 3 ? T("Loading map…","Carregando o mapa…","Cargando mapa…") : err, sizeof(status)); unlock();
    mapTryAt = millis() + (fails && fails < 3 ? 8000 : 60000);
  }
}

#ifdef R360_SIM
// So no simulador: um mapa pronto (sem internet)
void flightsSimMap(const uint16_t *img, uint8_t view)
{
  if(!mapImg) mapImg = (uint16_t *)heap_caps_malloc(LCD_W * LCD_H * 2, MALLOC_CAP_SPIRAM);
  memcpy(mapImg, img, LCD_W * LCD_H * 2);
  if(featMapNeedsDim(view)) mapTint(mapImg, 90, 0x00140Fu);
  else if(view == VIEW_BRIGHT) mapTint(mapImg, 200, 0);
  mapView = view; mapReady = true; mapStamp++; mapGen = featGen; mapTryAt = millis() + 600000;
}
#endif

void flightsBegin()
{
  mtx = xSemaphoreCreateMutex();
}

static volatile uint32_t nearAskAt = 0;
bool flightsNearest(char *a, size_t na, char *b, size_t nb)
{
  nearAskAt = millis() | 1;
  if(!lastFetch || millis() - lastFetch > 150000) return false;   // lista velha: o aviao ja passou
  bool ok = false; char d[16], ty[6] = "";
  lock();
  for(int i = 0; i < planeCount && !ok; i++) if(planes[i].call[0] && planes[i].alt >= 0) { strlcpy(a, planes[i].call, na); strlcpy(ty, planes[i].type, sizeof(ty)); fmtDist(d, sizeof(d), planes[i].distKm); ok = true; }
  unlock();
  if(ok) snprintf(b, nb, ty[0] ? "%s %s" : "%s%s", ty, d);
  return ok;
}

// Voo mais perto para o Inicio do painel
bool flightsHome(FlightHome *o)
{
  nearAskAt = millis() | 1;
  if(!lastFetch || millis() - lastFetch > 150000) return false;
  memset(o, 0, sizeof(*o));
  lock();
  for(int i = 0; i < planeCount && !o->call[0]; i++)
  {
    const Plane &p = planes[i]; if(!p.call[0] || p.alt < 0) continue;
    strlcpy(o->call, p.call, sizeof(o->call)); strlcpy(o->type, p.type[0] ? typeName(p.type) : "", sizeof(o->type));
    fmtAlt(o->alt, sizeof(o->alt), p.alt); fmtDist(o->dist, sizeof(o->dist), p.distKm);
    if(const Route *r = routeFind(p.call)) if(r->ok) { strlcpy(o->from, r->from, sizeof(o->from)); strlcpy(o->to, r->to, sizeof(o->to)); }
    if(!routeFresh(routeFind(p.call))) strlcpy(routeHome, p.call, sizeof(routeHome));
  }
  unlock();
  return o->call[0];
}

void flightsWork()
{
  if(!netConnected()) return;
  if(uiCurrent() != SCR_FLIGHTS)
  {
    // o relogio de palhetas mostra o voo mais perto: so a lista, uma vez por minuto
    if(nearAskAt && millis() - nearAskAt < 30000 && (!lastFetch || millis() - lastFetch >= 60000)) { lastFetch = millis() | 1; fetchFlights(); }
    if(routeHome[0]) { char c[10]; lock(); strlcpy(c, routeHome, sizeof(c)); routeHome[0] = 0; unlock(); fetchRoute(c); }
    return;
  }
  bool viewChanged = false;
  if(feat.fStyle == VIEW_AUTO)
  {
    static uint32_t checkAt = 0;
    if((int32_t)(millis() - checkAt) >= 0)
    {
      checkAt = millis() + 60000;
      double cLat, cLon; featFlightsCenter(cLat, cLon, nullptr);
      viewChanged = featViewNow(VIEW_AUTO, cLat, cLon) != mapView;
    }
  }
  if((mapGen != featGen || viewChanged) && (int32_t)(millis() - mapTryAt) >= 0) buildMap();
  if(!lastFetch || opened || millis() - lastFetch >= feat.fRefresh * 1000UL)
  {
    opened = false;
    lastFetch = millis();
    fetchFlights();
  }
  if(routeWanted[0])
  {
    char c[10]; lock(); strlcpy(c, routeWanted, sizeof(c)); routeWanted[0] = 0; unlock();
    fetchRoute(c);
  }
  else if(feat.fRoute && millis() - routeBgAt > 1500)   // rotas do mapa: do aviao mais perto para o mais longe
  {
    char c[10] = "";
    lock();
    for(int i = 0; i < planeCount && !c[0]; i++)
    {
      const Plane &p = planes[i]; const char *n = p.call;
      if(p.distKm > feat.fRadiusKm || !(isalpha(n[0]) && isalpha(n[1]) && isalpha(n[2]) && isdigit(n[3]))) continue;   // so voo de empresa (TAM3204) tem rota
      if(!routeFresh(routeFind(n))) strlcpy(c, n, sizeof(c));
    }
    unlock();
    if(c[0]) fetchRoute(c);
    routeBgAt = millis();
  }
}

void flightsOpen() { opened = true; if(!lastFetch) strlcpy(status, netConnected() ? T("Searching planes…","Buscando aviões…","Buscando aviones…") : T("No internet","Sem internet","Sin internet"), sizeof(status)); }
void flightsClose() { inDetail = false; }
bool flightsAnimated() { return !inDetail && (feat.fLook == 0 || feat.fSweep); }
uint32_t flightsFrameMs() { return feat.fLook == 0 ? 200 : 40; }   // painel: avioes andam devagar; sonar: varredura
bool flightsInDetail() { return inDetail; }
int flightsCount() { return planeCount; }
const char *flightsStatus() { return status; }

static int indexOfSel()
{
  for(int i = 0; i < planeCount; i++) if(!strcmp(planes[i].hex, selHex)) return i;
  return -1;
}

static void requestRoute(const Plane &p)
{
  if(!p.call[0]) return;
  if(routeFresh(routeFind(p.call))) return;
  strlcpy(routeWanted, p.call, sizeof(routeWanted));
}

void flightsLongPress()
{
  lock();
  if(!inDetail && planeCount)
  {
    inDetail = true;
    if(indexOfSel() < 0) strlcpy(selHex, planes[0].hex, sizeof(selHex));
    const int i = indexOfSel();
    if(i >= 0) requestRoute(planes[i]);
  }
  else inDetail = false;
  unlock();
}

bool flightsStep(int d)
{
  if(!inDetail) return false;
  lock();
  if(planeCount)
  {
    int i = indexOfSel(); if(i < 0) i = 0;
    i = ((i + d) % planeCount + planeCount) % planeCount;
    strlcpy(selHex, planes[i].hex, sizeof(selHex));
    requestRoute(planes[i]);
  }
  unlock();
  return true;
}

bool flightsShortPress()
{
  if(!inDetail) return false;
  lock();
  if(planeCount)
  {
    int i = indexOfSel();
    i = (i + 1) % planeCount;
    strlcpy(selHex, planes[i].hex, sizeof(selHex));
    requestRoute(planes[i]);
  }
  unlock();
  return true;
}

// ---- Desenho ----
static uint32_t altColor(int32_t ft)
{
  if(ft < 0) return 0x9AA5A3u;
  if(ft < 10000) return 0xFFD65Au;
  if(ft < 25000) return 0x5FFFD2u;
  return 0x7FD8FFu;
}

static uint32_t altColorBright(int32_t ft)
{
  if(ft < 0) return 0x555F5Du;
  if(ft < 10000) return 0xC26A00u;
  if(ft < 25000) return 0x00806Au;
  return 0x1F5FBFu;
}

static void planeShape(float x, float y, float trk, uint32_t col, float size)
{
  const float a = (trk - 90) * DEG_TO_RAD;
  const float ca = cosf(a), sa = sinf(a);
  auto P = [&](float fx, float fy, float &ox, float &oy) { ox = x + fx * ca - fy * sa; oy = y + fx * sa + fy * ca; };
  float x0, y0, x1, y1, x2, y2, x3, y3;
  P(size, 0, x0, y0); P(-size * 0.7f, size * 0.62f, x1, y1); P(-size * 0.35f, 0, x2, y2); P(-size * 0.7f, -size * 0.62f, x3, y3);
  canvas.fillTriangle(x0, y0, x1, y1, x2, y2, col);
  canvas.fillTriangle(x0, y0, x2, y2, x3, y3, col);
  gfxBlendLine(x0, y0, x1, y1, col, 200); gfxBlendLine(x1, y1, x2, y2, col, 140);
  gfxBlendLine(x2, y2, x3, y3, col, 140); gfxBlendLine(x3, y3, x0, y0, col, 200);
}

static void drawRadar()
{
  const bool haveMap = feat.fStyle != VIEW_PLAIN && mapReady && mapImg;
  const bool bright = haveMap && mapView == VIEW_BRIGHT;
  if(haveMap) memcpy(canvas.getBuffer(), mapImg, LCD_W * LCD_H * 2);
  else canvas.fillScreen(C_BG);

  const float kmPerPx = feat.fRadiusKm / (float)R_PX;
  const uint32_t ringCol = bright ? 0x2E6E62u : haveMap ? 0x3FA08Cu : C_RING2;
  const uint32_t labelCol = bright ? 0x0B1716u : C_TEXT;
  const char *centerLabel = nullptr; double dl, dn; featFlightsCenter(dl, dn, &centerLabel);
  struct Box { int x0, y0, x1, y1; } boxes[MAX_PLANES * 2 + 6]; int nb = 0;   // lugares ja ocupados por texto
  boxes[nb++] = {CX - 100, 306, CX + 100, LCD_H};
  if(centerLabel) boxes[nb++] = {CX - 50, 28, CX + 50, 56};
  if(feat.fRings)
  {
    for(int k = 1; k <= 3; k++)
    {
      const int r = R_PX * k / 3;
      canvas.drawCircle(CX, CY, r, ringCol);
      char b[16]; fmtDist(b, sizeof(b), feat.fRadiusKm * k / 3.0f);
      if(k == 3 && centerLabel) continue;   // o nome do aeroporto fica ali
      gfxText(b, CX + 4, CY - r + 10, FontSmall, bright ? 0x1F5A50u : haveMap ? 0x9FE8D8u : C_MUTED, middle_left);
      boxes[nb++] = {CX + 4, CY - r + 2, CX + 4 + gfxTextWidth(b, FontSmall), CY - r + 18};
    }
    canvas.drawFastHLine(CX - R_PX, CY, 2 * R_PX, ringCol);
    canvas.drawFastVLine(CX, CY - R_PX, 2 * R_PX, ringCol);
  }

  // Varredura com rastro que se apaga
  const float sweep = fmodf(millis() / 4000.0f * 360.0f, 360.0f);
  if(feat.fSweep)
  {
    for(int k = 0; k < 36; k++)
    {
      const float a = (sweep - k * 1.2f - 90) * DEG_TO_RAD;
      const uint8_t alpha = (uint8_t)(170 * (1 - k / 36.0f) * (1 - k / 36.0f));
      gfxBlendLine(CX, CY, CX + cosf(a) * R_PX, CY + sinf(a) * R_PX, bright ? 0x0E8C6Eu : C_ACCENT, k == 0 ? 255 : alpha);
    }
  }

  // Tamanho dos avioes e dos textos (Recursos -> Voos): o icone escala livre, o texto troca de fonte
  static const float SIZE_K[] = {0.75f, 1.0f, 1.3f, 1.6f};
  const int sz = feat.fSize <= 3 ? feat.fSize : 1;
  const float k = SIZE_K[sz];
  const uint8_t *lf = sz == 0 ? FxInter13 : sz == 1 ? FontSmall : FontBody;
  gfxFont(lf);
  const int lineH = canvas.fontHeight() + 1;
  const int silPx = (int)lroundf(30 * k);
  lock();
  for(int i = 0; i < planeCount; i++)   // os rotulos nao cobrem nenhum aviao
  {
    const float r = planes[i].distKm / kmPerPx, a = (planes[i].brg - 90) * DEG_TO_RAD; if(r > R_PX) continue;
    const int px = CX + cosf(a) * r, py = CY + sinf(a) * r, q = (int)(8 * k);
    boxes[nb++] = {px - q, py - q, px + q, py + q};
  }
  for(int i = planeCount - 1; i >= 0; i--)   // mais perto por cima
  {
    const Plane &p = planes[i];
    const float r = p.distKm / kmPerPx;
    const float a = (p.brg - 90) * DEG_TO_RAD;
    const uint32_t colA = bright ? altColorBright(p.alt) : altColor(p.alt);
    if(r > R_PX)
    {
      // fora do raio: ponto na borda
      canvas.fillSmoothCircle(CX + cosf(a) * (R_PX + 8), CY + sinf(a) * (R_PX + 8), 3 * k, feat.fColorBy == 2 ? feat.fColor : colA);
      continue;
    }
    const float x = CX + cosf(a) * r, y = CY + sinf(a) * r;
    const bool sel = !strcmp(p.hex, selHex);
    const uint32_t col = feat.fColorBy == 3 && p.alt >= 0 ? (bright ? 0x101A20u : 0xFFFFFFu) : feat.fColorBy == 2 ? feat.fColor
                       : feat.fColorBy == 1 && p.cat >= 0 && p.alt >= 0 ? (bright ? CAT_COL_BRIGHT[p.cat] : CAT_COL[p.cat]) : colA;
    if(feat.fVectors && p.gs > 30)
    {
      const float len = min(60.0f, p.gs * 1.852f / 60.0f / kmPerPx * 2);   // 2 minutos a frente
      const float ta = (p.track - 90) * DEG_TO_RAD;
      gfxBlendLine(x, y, x + cosf(ta) * len, y + sinf(ta) * len, col, 150);
    }
    const uint8_t *sil = feat.fIcon == 0 ? packSil30(p.cat, (int)lroundf(p.track / 10.0f)) : nullptr;
    if(sil)
    {
      if(sel && !bright) gfxGlow(x, y, 22 * k, col, 90);
      if(sz == 1)
      {
        if(!bright) gfxMask(sil, 30, 30, x - 15 + 1, y - 15 + 2, 0x000000u, 150);   // sombra
        gfxMask(sil, 30, 30, x - 15, y - 15, col);
      }
      else
      {
        if(!bright) gfxMaskScaled(sil, 30, 30, x + 1, y + 2, silPx, 0x000000u, 150);
        gfxMaskScaled(sil, 30, 30, x, y, silPx, col);
      }
      if(sel) canvas.drawCircle(x, y, 18 * k, labelCol);
    }
    else
    {
      planeShape(x, y, p.track, col, 8 * k);
      if(sel) canvas.drawCircle(x, y, 13 * k, labelCol);
    }

    // Rotulos sem sobreposicao
    char l1[16] = "", l2[16] = "", l3[20]; routeLabel(p, l3, sizeof(l3));
    if(feat.fCallsign) strlcpy(l1, p.call[0] ? p.call : p.hex, sizeof(l1));
    if(feat.fAltitude) fmtAlt(l2, sizeof(l2), p.alt);
    else if(feat.fType) strlcpy(l2, p.type, sizeof(l2));
    if(!l1[0] && !l2[0] && !l3[0]) continue;
    gfxFont(lf);
    const int w = max(max(canvas.textWidth(l1), canvas.textWidth(l2)), canvas.textWidth(l3));
    const int h = (!!l1[0] + !!l2[0] + !!l3[0]) * lineH;
    const int off = (int)lroundf((sil ? 16 : 11) * k);
    int lx = x + off, ly = y - h / 2;
    if(lx + w > CX + gfxRoundHalfWidth(ly + h / 2, 6)) lx = x - off - w;
    auto hits = [&]() { for(int q = 0; q < nb; q++) if(lx < boxes[q].x1 && lx + w > boxes[q].x0 && ly < boxes[q].y1 && ly + h > boxes[q].y0) return true; return false; };
    if(hits())
    {
      lx = lx > x ? x - off - w : x + off;   // tenta do outro lado
      const int hw = gfxRoundHalfWidth(ly, 8), h2 = gfxRoundHalfWidth(ly + h, 8), lim = min(hw, h2);
      if(lx < CX - lim || lx + w > CX + lim || hits()) continue;
    }
    boxes[nb++] = {lx, ly, lx + w, ly + h};
    int ty = ly + lineH / 2;
    if(l1[0]) { gfxText(l1, lx, ty, lf, labelCol, middle_left); ty += lineH; }
    if(l3[0]) { gfxText(l3, lx, ty, lf, bright ? 0x8A4600u : 0xFFD08Au, middle_left); ty += lineH; }
    if(l2[0]) gfxText(l2, lx, ty, lf, col, middle_left);
  }
  const int count = planeCount;
  char st[64]; strlcpy(st, status, sizeof(st));
  unlock();

  // Centro (sua posicao ou o aeroporto)
  canvas.fillSmoothCircle(CX, CY, 4, labelCol);
  canvas.drawCircle(CX, CY, 7, labelCol);
  if(centerLabel)
  {
    const int w = gfxTextWidth(centerLabel, FontSmall) + 18;
    canvas.fillSmoothRoundRect(CX - w / 2, 30, w, 24, 12, bright ? 0xFFFFFFu : 0x0B1716u);
    gfxText(centerLabel, CX, 42, FontSmall, bright ? 0x0B1716u : C_ACCENT);
  }

  char b[40];
  if(st[0]) gfxTextFit(st, CX, 318, 200, FontSmall, C_WARN);
  else { snprintf(b, sizeof(b), count == 1 ? T("%d plane","%d avião","%d avión") : T("%d planes","%d aviões","%d aviones"), count); gfxText(b, CX, 318, FontSmall, bright ? 0x1F3A36u : C_MUTED); }
  if(haveMap) gfxText(mapAttribution(featMapStyle(mapView)), CX, 340, FontSmall, bright ? 0x3D5C56u : 0x6C8C86u);
}

static void drawDetail()
{
  if(!gfxImage("bg_obsidian")) gfxBackground();
  lock();
  int i = indexOfSel();
  if(i < 0 && planeCount) { i = 0; strlcpy(selHex, planes[0].hex, sizeof(selHex)); }
  if(i < 0) { unlock(); inDetail = false; gfxStatusLine(T("No plane","Nenhum avião","Sin avión"), C_MUTED); return; }
  const Plane p = planes[i];
  const int count = planeCount;
  Route r; memset(&r, 0, sizeof(r));
  if(const Route *x = routeFind(p.call)) r = *x;
  unlock();

  char b[64];
  const int cat = p.cat >= 0 && p.cat <= 6 ? p.cat : CAT_NARROW;
  const uint8_t *big = packSil150(cat);
  if(big)
  {
    gfxGlow(CX, 98, 92, CAT_COL[cat], 60);
    gfxMaskScaled(big, 150, 150, CX + 3, 101, 112, 0x000000u, 140);
    gfxMaskScaled(big, 150, 150, CX, 98, 112, 0xE6F7F1u);
  }
  else gfxText(p.call[0] ? p.call : p.hex, CX, 98, FontTitle, C_ACCENT);

  gfxTextShadowFit(p.type[0] ? typeName(p.type) : T("Unknown model","Modelo desconhecido","Modelo desconocido"), CX, 172, 270, FontTitle, C_TEXT);
  snprintf(b, sizeof(b), "%s · %s%s%s", p.call[0] ? p.call : p.hex, CAT_NAMES[uiLang][cat], r.airline[0] ? " · " : "", r.airline);
  gfxTextFit(b, CX, 199, 280, FontSmall, CAT_COL[cat]);

  if(r.ok)
  {
    snprintf(b, sizeof(b), "%s  →  %s", r.from, r.to);
    gfxText(b, CX, 228, FontBody, C_TEXT);
  }
  else gfxText(r.call[0] ? T("Unknown route","Rota desconhecida","Ruta desconocida") : T("Finding route…","Buscando rota…","Buscando ruta…"), CX, 228, FontSmall, C_MUTED);

  struct Cell { const char *label; char value[24]; uint32_t col; } cells[5];
  cells[0].label = T("Altitude","Altitude","Altitud"); fmtAlt(cells[0].value, sizeof(cells[0].value), p.alt); cells[0].col = altColor(p.alt);
  cells[1].label = T("Speed","Velocidade","Velocidad"); fmtSpeed(cells[1].value, sizeof(cells[1].value), p.gs); cells[1].col = C_TEXT;
  cells[2].label = T("Distance","Distância","Distancia"); fmtDist(cells[2].value, sizeof(cells[2].value), p.distKm); cells[2].col = C_TEXT;
  cells[3].label = T("Heading","Rumo","Rumbo"); snprintf(cells[3].value, sizeof(cells[3].value), "%d° %s", (int)lroundf(p.track), compass(p.track)); cells[3].col = C_TEXT;
  cells[4].label = p.reg[0] ? T("Registration","Matrícula","Matrícula") : "Vertical";
  if(p.reg[0]) strlcpy(cells[4].value, p.reg, sizeof(cells[4].value));
  else if(abs(p.vrate) < 200) strlcpy(cells[4].value, T("level","nivelado","nivelado"), sizeof(cells[4].value));
  else snprintf(cells[4].value, sizeof(cells[4].value), "%s %d fpm", p.vrate > 0 ? "↑" : "↓", abs(p.vrate));
  cells[4].col = C_TEXT;
  for(int k = 0; k < 3; k++)
  {
    const int x = CX + (k - 1) * 100;
    gfxText(cells[k].label, x, 258, FontSmall, C_MUTED);
    if(gfxTextWidth(cells[k].value, FontBody) <= 98) gfxText(cells[k].value, x, 280, FontBody, cells[k].col);
    else gfxTextFit(cells[k].value, x, 280, 98, FontSmall, cells[k].col);
  }
  for(int k = 3; k < 5; k++)
  {
    const int x = CX + (k == 3 ? -54 : 54);
    gfxText(cells[k].label, x, 306, FontSmall, C_MUTED);
    gfxTextFit(cells[k].value, x, 326, 100, FontBody, cells[k].col);
  }
  snprintf(b, sizeof(b), T("%d of %d","%d de %d","%d de %d"), i + 1, count);
  gfxText(b, CX, 348, FontSmall, C_MUTED);
}

// ================= Painel de voo: mapa de verdade, bussola fina na borda e a leitura do aviao em destaque =================
static const uint32_t AMBER = 0xFFC061u;
static const float HUD_R = 148;   // borda util do mapa (dentro da bussola)

static void hudBase(bool haveMap, bool bright)
{
  uint32_t k = gfxHash(gfxHash(gfxHash(gfxHash(1, "voos"), (int)mapStamp), haveMap), feat.fRadiusKm);
  k = gfxHash(gfxHash(gfxHash(gfxHash(k, feat.fDistU), feat.fRings), uiLang), bright);
  if(gfxLayer(k)) return;
  if(haveMap) memcpy(canvas.getBuffer(), mapImg, LCD_W * LCD_H * 2); else canvas.fillScreen(0x0B1218u);
  gfxArc(CX, CY, 152, 182, 0, 360, 0x070B0Fu, 212);
  gfxArc(CX, CY, 151.5f, 152.5f, 0, 360, 0xC8D6DEu, 150);
  for(int i = 0; i < 72; i++) gfxTick(CX, CY, 153, i % 6 ? (i & 1 ? 157 : 159) : 162, i * 5, i % 6 ? 0.9f : 1.6f, 0xD2DEE6u, i % 6 ? 190 : 240);
  const char *card[4] = {"N", T("E","L","E"), "S", T("W","O","O")};
  for(int i = 0; i < 12; i++)
  {
    char b[4]; snprintf(b, sizeof(b), "%d", i * 3);
    gfxRimText(i % 3 ? b : card[i / 3], 170, i * 30 + 0.01f, i % 3 ? FxR11 : FxR15, i % 3 ? 0xC4D0D7u : 0xFFFFFFu);
  }
  if(feat.fRings)
    for(int q = 1; q <= 2; q++)
    {
      const float r = R_PX * q / 3.0f;
      gfxArc(CX, CY, r - 0.5f, r + 0.5f, 0, 360, bright ? 0x1C2A33u : 0xC8D6DEu, 105);
      char b[16]; fmtDist(b, sizeof(b), feat.fRadiusKm * q / 3.0f);
      gfxRimText(b, r + 9, 0.01f, FxR11, bright ? 0x101A20u : 0xDBE5EAu);
    }
  // faixa escura para a leitura de baixo
  uint16_t *buf = (uint16_t *)canvas.getBuffer();
  for(int y = 238; y < 326; y++)
  {
    const int hw = (int)sqrtf(max(0.0f, 151.0f * 151 - (y - CY) * (y - CY)));
    const float t = 1 - fabsf(y - 284) / 46.0f; if(t <= 0) continue;
    for(int x = CX - hw; x < CX + hw; x++) { uint16_t &p = buf[y * LCD_W + x]; p = gfxBlend(p, 0x05090Du, (uint8_t)(min(1.0f, t * 1.7f) * 214)); }
  }
  gfxLayerSave(k);
}

static void drawHud()
{
  const bool haveMap = feat.fStyle != VIEW_PLAIN && mapReady && mapImg;
  const bool bright = haveMap && mapView == VIEW_BRIGHT;
  hudBase(haveMap, bright);
  const float kmPerPx = feat.fRadiusKm / (float)R_PX;
  static const float SIZE_K[] = {0.75f, 0.9f, 1.15f, 1.4f};
  const int sz = feat.fSize <= 3 ? feat.fSize : 1; const float k = SIZE_K[sz];
  const uint8_t *lf = sz <= 1 ? FxR11 : FxR15;
  const uint32_t ink = bright ? 0x101A20u : 0xF2F5F7u;
  gfxDot(CX, CY, 3, ink); gfxArc(CX, CY, 6.4f, 7.6f, 0, 360, ink, 230);

  lock();
  // destaque: roda entre os avioes visiveis, 6 s cada
  static uint32_t selAt = 0;
  int sel = indexOfSel(), vis = 0;
  auto inView = [&](const Plane &p) { return p.distKm / kmPerPx <= HUD_R; };
  for(int i = 0; i < planeCount; i++) vis += inView(planes[i]);
  if(planeCount && (sel < 0 || !inView(planes[sel]) || millis() - selAt > 6000))
  {
    for(int q = 1; q <= planeCount; q++) { const int i = (max(sel, -1) + q) % planeCount; if(!vis || inView(planes[i])) { sel = i; break; } }
    if(sel < 0) sel = 0;
    strlcpy(selHex, planes[sel].hex, sizeof(selHex)); selAt = millis();
  }
  struct Box { int x0, y0, x1, y1; } boxes[MAX_PLANES * 2 + 2]; int nb = 0;
  struct timeval tv; gettimeofday(&tv, nullptr);
#ifdef R360_SIM
  tv.tv_sec = time(nullptr); tv.tv_usec = 0;
#endif
  const double now = tv.tv_sec + tv.tv_usec / 1e6;
  auto place = [&](const Plane &p, float &x, float &y, float &ta) {   // anda sozinho entre uma consulta e outra (rumo e velocidade do proprio aviao)
    const float adv = p.alt < 0 ? 0 : constrain((float)(now - p.posAt), 0.0f, 30.0f) * p.gs * 1.852f / 3600.0f / kmPerPx;
    ta = p.track * DEG_TO_RAD; gfxPt(CX, CY, p.distKm / kmPerPx, p.brg, x, y); x += sinf(ta) * adv; y -= cosf(ta) * adv;
  };
  for(int i = 0; i < planeCount; i++)   // os rotulos nao cobrem nenhum aviao
  {
    float x, y, ta; place(planes[i], x, y, ta); const int r = i == sel ? (int)(20 * k) : (int)(9 * k);
    boxes[nb++] = {(int)x - r, (int)y - r, (int)x + r, (int)y + r};
  }
  for(int o = 0; o <= planeCount; o++)   // o destaque primeiro na disputa de lugar dos rotulos e por ultimo no desenho
  {
    const bool last = o == planeCount; if(!last && o == sel) continue;
    if(last && sel < 0) break;
    const Plane &p = planes[last ? sel : o];
    float x, y, ta; place(p, x, y, ta);
    const float rr = sqrtf((x - CX) * (x - CX) + (y - CY) * (y - CY));
    const uint32_t col = last ? (bright ? 0xD06A00u : AMBER) : p.alt < 0 ? 0x9AA5A3u : feat.fColorBy == 3 ? ink : feat.fColorBy == 2 ? feat.fColor
                       : feat.fColorBy == 1 && p.cat >= 0 ? (bright ? CAT_COL_BRIGHT[p.cat] : CAT_COL[p.cat]) : bright ? altColorBright(p.alt) : altColor(p.alt);
    if(last)
    {
      // marcador do rumo na bussola
      const float br = atan2f(x - CX, CY - y) * RAD_TO_DEG;
      float m[3][2]; gfxPt(CX, CY, 151, br, m[0][0], m[0][1]); gfxPt(CX, CY, 163, br - 3.4f, m[1][0], m[1][1]); gfxPt(CX, CY, 163, br + 3.4f, m[2][0], m[2][1]);
      gfxPoly(m, 3, AMBER);
    }
    if(rr > HUD_R - 6) { if(!last) { float ex, ey; gfxPt(CX, CY, 148, atan2f(x - CX, CY - y) * RAD_TO_DEG, ex, ey); gfxDot(ex, ey, 2, col); } continue; }
    if(feat.fVectors && p.gs > 30) for(int t = 0; t < 6; t++) gfxSeg(x - sinf(ta) * (8 + t * 6), y + cosf(ta) * (8 + t * 6), x - sinf(ta) * (14 + t * 6), y + cosf(ta) * (14 + t * 6), 0.7f, 0.7f, col, (uint8_t)((last ? 190 : 110) * (6 - t) / 6));   // rastro
    const uint8_t *sil = feat.fIcon == 0 ? packSil30(p.cat, (int)lroundf(p.track / 10.0f)) : nullptr;
    const int px = (int)lroundf(30 * k * (last ? 1.15f : 1));
    if(sil)
    {
      if(!bright) gfxMaskScaled(sil, 30, 30, x + 1, y + 3, px, 0x000000u, 150);
      gfxMaskScaled(sil, 30, 30, x, y, px, col);
    }
    else planeShape(x, y, p.track, col, 8 * k);
    if(last) { gfxArc(x, y, 18.4f * k, 19.6f * k, 0, 360, col, 235); continue; }
    if(!feat.fCallsign && !feat.fAltitude && !feat.fType && !feat.fRoute) continue;
    char l[24] = "", rt[20]; routeLabel(p, rt, sizeof(rt));
    if(feat.fCallsign) strlcpy(l, p.call[0] ? p.call : p.hex, sizeof(l));
    else if(feat.fType) strlcpy(l, p.type, sizeof(l));
    else if(feat.fAltitude) fmtAlt(l, sizeof(l), p.alt);
    if(!l[0]) { strlcpy(l, rt, sizeof(l)); rt[0] = 0; }   // so a rota
    if(!l[0]) continue;
    // com a rota sao duas linhas; se nao couber, tenta so a primeira
    for(int lines = rt[0] ? 2 : 1; lines; lines--)
    {
    const int w = max(gfxTextWidth(l, lf), lines > 1 ? gfxTextWidth(rt, lf) : 0), lh = canvas.fontHeight(), h = lh * lines, off = (int)(14 * k) + 2;
    const int ly = lroundf(y) - h / 2;
    const float lim = sqrtf(max(0.0f, 146.0f * 146 - (fabsf(y - CY) + h / 2) * (fabsf(y - CY) + h / 2)));
    int lx = x + off; if(lx + w > CX + lim) lx = x - off - w;
    auto bad = [&]() {
      if(lx < CX - lim || lx + w > CX + lim || ly + h > 250) return true;   // nunca por cima da leitura de baixo
      for(int q = 0; q < nb; q++) if(lx < boxes[q].x1 + 2 && lx + w > boxes[q].x0 - 2 && ly < boxes[q].y1 && ly + h > boxes[q].y0) return true;
      return false;
    };
    bool clash = bad();
    if(clash) { lx = lx > x ? (int)x - off - w : (int)x + off; clash = bad(); }   // tenta do outro lado
    if(feat.fRings && abs(lx + w / 2 - CX) < w / 2 + 20) for(int q = 1; q <= 2; q++) { const int ry = CY - R_PX * q / 3 - 9; if(ly < ry + 8 && ly + h > ry - 8) clash = true; }
    if(clash) continue;
    boxes[nb++] = {lx, ly, lx + w, ly + h};
    const uint32_t sh = bright ? 0xF2F5F7u : 0x05080Cu;
    gfxTextShadow(l, lx, ly + lh / 2, lf, ink, middle_left, sh);
    if(lines > 1) gfxTextShadow(rt, lx, ly + lh + lh / 2, lf, bright ? 0x8A4600u : 0xFFD08Au, middle_left, sh);
    break;
    }
  }
  Plane p; char rt[20] = ""; const bool have = sel >= 0 && sel < planeCount; if(have) { p = planes[sel]; routeLabel(p, rt, sizeof(rt)); }
  const int count = planeCount; char st[64]; strlcpy(st, status, sizeof(st));
  unlock();

  char b[64], a1[20], a2[20];
  const char *label = nullptr; double dl, dn; featFlightsCenter(dl, dn, &label);
  if(st[0]) gfxTextShadowFit(st, CX, 282, 200, FxR15, 0xFFD65Au);
  else if(have)
  {
    const char *nm = p.call[0] ? p.call : p.hex;
    if(rt[0])   // numero do voo e, ao lado, de onde para onde
    {
      const int w1 = gfxTextWidth(nm, FontBody), w2 = gfxTextWidth(rt, FxR15), x0 = CX - (w1 + 9 + w2) / 2;
      gfxTextShadow(nm, x0, 270, FontBody, AMBER, middle_left); gfxTextShadow(rt, x0 + w1 + 9, 271, FxR15, 0xFFFFFFu, middle_left);
    }
    else gfxTextShadow(nm, CX, 270, FontBody, AMBER);
    fmtAlt(a1, sizeof(a1), p.alt); fmtDist(a2, sizeof(a2), p.distKm);
    snprintf(b, sizeof(b), "%s · %s", a1, a2);
    gfxTextShadowFit(b, CX, 293, 186, FxR15, 0xFFFFFFu);
  }
  else gfxTextShadow(T("No planes nearby","Nenhum avião por perto","Ningún avión cerca"), CX, 282, FxR15, 0xFFFFFFu);
  if(haveMap) { const char *at = mapAttribution(featMapStyle(mapView)); if(at && at[0]) gfxTextShadowFit(at, CX, 313, 120, FxR11, 0x9AA6B0u); }
  else if(count > 1) { snprintf(b, sizeof(b), T("%d planes","%d aviões","%d aviones"), count); gfxTextShadow(b, CX, 313, FxR11, 0x9AA6B0u); }
}

static void drawTicket()
{
  lock();
  int i = indexOfSel();
  if(i < 0 && planeCount) { i = 0; strlcpy(selHex, planes[0].hex, sizeof(selHex)); }
  if(i < 0) { unlock(); inDetail = false; return; }
  const Plane p = planes[i];
  Route r; memset(&r, 0, sizeof(r)); if(const Route *x = routeFind(p.call)) r = *x;
  unlock();
  uint32_t k = gfxHash(1, "ficha");
  if(!gfxLayer(k)) { gfxPhoto("sky_cloudy_day", 0x5C6E84u, 0x8496AAu, 0xC3CDD7u); gfxShade(0, 251, 0x04070Bu, 95, 226); gfxShade(251, LCD_H, 0x04070Bu, 226, 226); gfxLayerSave(k); }
  char b[72], v[24];
  gfxTextShadowFit(p.call[0] ? p.call : p.hex, CX, 64, 200, FontTitle, 0xFFFFFFu);
  gfxTextShadowFit(p.type[0] ? typeName(p.type) : T("Unknown model","Modelo desconhecido","Modelo desconocido"), CX, 92, 258, FontSmall, 0xDCE3EAu);
  // rota: arco com o aviao no ponto em que ele esta de verdade
  auto Q = [](float f, float &x, float &y) { x = 86 + 188 * f; y = 170 - 4 * f * (1 - f) * 34; };
  float prog = -1;
  if(r.ok && r.pos)
  {
    float d0, d1, bb; distBrg(r.fLat, r.fLon, p.lat, p.lon, d0, bb); distBrg(p.lat, p.lon, r.tLat, r.tLon, d1, bb);
    if(d0 + d1 > 1) prog = constrain(d0 / (d0 + d1), 0.02f, 0.98f);
  }
  float x0, y0, x1, y1; Q(0, x0, y0);
  for(int q = 1; q <= 30; q++) { Q(q / 30.0f, x1, y1); const bool done = q / 30.0f <= prog; gfxSeg(x0, y0, x1, y1, done ? 1.3f : 0.7f, done ? 1.3f : 0.7f, done ? AMBER : 0xFFFFFFu, done ? 255 : 110); x0 = x1; y0 = y1; }
  if(prog >= 0)
  {
    float px, py, qx, qy; Q(prog, px, py); Q(min(1.0f, prog + 0.02f), qx, qy);
    const uint8_t *big = packSil150(p.cat >= 0 && p.cat <= 6 ? p.cat : CAT_NARROW);
    const int deg = (int)lroundf(atan2f(qx - px, py - qy) * RAD_TO_DEG / 10); const uint8_t *sil = packSil30(p.cat >= 0 ? p.cat : CAT_NARROW, (deg + 36) % 36); (void)big;
    if(sil) { gfxMaskScaled(sil, 30, 30, px + 1, py + 3, 34, 0x000000u, 150); gfxMaskScaled(sil, 30, 30, px, py, 34, 0xFFFFFFu); }
    else gfxDot(px, py, 5, 0xFFFFFFu);
  }
  if(r.ok) { gfxTextShadow(r.from, 82, 191, FontBody, 0xFFFFFFu); gfxTextShadow(r.to, 278, 191, FontBody, 0xFFFFFFu); if(r.airline[0]) gfxTextFit(r.airline, CX, 191, 126, FxR15, 0xC2CCD6u); }
  else gfxTextFit(r.call[0] ? T("route unknown","rota desconhecida","ruta desconocida") : T("finding route…","buscando rota…","buscando ruta…"), CX, 191, 200, FxR15, 0xC2CCD6u);
  static const int16_t HW[4] = {134, 128, 114, 92};
  const char *lb[4] = {T("Altitude","Altitude","Altitud"), T("Speed","Velocidade","Velocidad"), T("Distance","Distância","Distancia"), T("Heading","Rumo","Rumbo")};
  for(int q = 0; q < 4; q++)
  {
    const int y = 225 + q * 28;
    if(q == 0) fmtAlt(v, sizeof(v), p.alt); else if(q == 1) fmtSpeed(v, sizeof(v), p.gs); else if(q == 2) fmtDist(v, sizeof(v), p.distKm); else snprintf(v, sizeof(v), "%d° %s", (int)lroundf(p.track), compass(p.track));
    gfxRule(CX, y - 14, HW[q], 50);
    gfxText(lb[q], CX - HW[q], y, FontSmall, 0xBFC9D3u, middle_left);
    gfxTextFit(v, CX + HW[q], y, 130, FontSmall, 0xFFFFFFu, middle_right);
  }
  (void)b;
}

void flightsDraw()
{
  if(feat.fLook == 0) { if(inDetail) drawTicket(); if(!inDetail) drawHud(); return; }
  if(inDetail) drawDetail(); else drawRadar();
}
