// ---- Relogios animados: ./sim . relogios            um quadro de cada fundo
//                         ./sim . modelos [estilo]    os 10 modelos da hora num fundo
//                         ./sim . filme estilo n passo  n quadros seguidos (para ver o movimento)
static void clockShot(const char *n, int warm = 3, int step = 100) { for(int i = 0; i < warm; i++) { simMillis += step; clockDraw(); } save(n); }
// ./sim . wpsd    hotspot WPSD: sem lh.php, ultimos ouvidos em JSON
static std::string wpsdJson(int n, bool live, int cut = 0)
{
  std::string j = "["; const char *C[] = {"PY2ABC", "W1AW", "EA3XYZ", "JA1ZZZ", "DL0AAA"}, *T[] = {"TG 91", "TG 724", "TG 3100", "9990", "TG 2141"};
  for(int i = 0; i < n; i++)
  {
    const time_t t = simNow - i * 130 - 4; struct tm u; gmtime_r(&t, &u); char b[320];
    snprintf(b, sizeof(b), "%s{\"time_utc\":\"%04d-%02d-%02d %02d:%02d:%02d.123\",\"mode\":\"%s\",\"callsign\":\"%s\",\"name\":\"Op\",\"callsign_suffix\":\"\",\"target\":\"%s\",\"src\":\"%s\",\"duration\":\"%s\",\"loss\":\"0%%\"}", i ? "," : "",
      u.tm_year + 1900, u.tm_mon + 1, u.tm_mday, u.tm_hour, u.tm_min, u.tm_sec, i % 4 == 3 ? "YSF" : i & 1 ? "DMR Slot 1" : "DMR Slot 2", C[i % 5], T[i % 5], i & 1 ? "RF" : "Net", !i && live ? "" : i == 5 ? "DMR Data" : "12.4");
    j += b;
  }
  j += "]"; if(cut) j.resize(j.size() - min((size_t)cut, j.size())); return j;
}
static void wpsd()
{
  overrideFail["lh.php"] = 404; feat.scrDmr = true; simScreen = SCR_DMR; char b[24];
  for(int k = 0; k < 2; k++) { overrideData["/api/?limit"] = wpsdJson(14, k); for(int i = 0; i < 6; i++) { dmrOpen(); dmrWork(); simMillis += 5000; } dmrDraw(); snprintf(b, sizeof(b), "w_%d", k); save(b); }
  dmrLongPress(); dmrDraw(); save("w_2"); printf("estado: \"%s\"\n", dmrStatus()); dmrLongPress();
  for(int c = 1; c < 1500; c += 37) { overrideData["/api/?limit"] = wpsdJson(9, c & 1, c); dmrOpen(); dmrWork(); dmrDraw(); }
  for(const char *bad : {"", "{}", "[]", "[1,2]", "[{}]", "<html>", "[{\"mode\":\"DMR\",\"callsign\":\"X\",\"time_utc\":\"9999-99-99 99:99:99\"}]"}) { overrideData["/api/?limit"] = bad; overrideFail["192."] = 404; overrideFail.erase("192."); dmrOpen(); dmrWork(); dmrDraw(); printf("%-10.10s -> \"%s\"\n", bad, dmrStatus()); }
}

static int anim(const std::string &mode, int argc, char **argv)
{
  weatherWork(); simScreen = SCR_CLOCK; feat.autoDates = false; char b[48]; uiLang = getenv("R360_LANG") ? atoi(getenv("R360_LANG")) : 1; if(getenv("R360_COR")) feat.hColor = strtoul(getenv("R360_COR"), nullptr, 16);
  int H = 20, M = 8, D = 25; if(getenv("R360_HM")) sscanf(getenv("R360_HM"), "%d:%d", &H, &M);
  simNow = local(2026, 12, D, H, M, 32); simMillis = getenv("R360_MS") ? atoi(getenv("R360_MS")) : 103000; feat.hModel = getenv("R360_MODELO") ? atoi(getenv("R360_MODELO")) : 0;
  if(getenv("R360_SHEET")) { const char *n = getenv("R360_SHEET"); int w, h; sscanf(getenv("R360_WH"), "%d,%d", &w, &h); uint8_t *p = sheetGray(n, w, h); printf("%s %p\n", n, p); if(p) { FILE *f = fopen("/tmp/sheet.raw", "wb"); fwrite(p, 1, w * h, f); fclose(f); } return 0; }
  if(mode == "relogios") for(int st = CLK_NEWYEAR; st < CLK_COUNT; st++) { feat.cStyle = st; snprintf(b, sizeof(b), "a_%d", st); clockShot(b); }
  if(mode == "modelos")
    for(int st : {0, 14, 15, 16, 17, 18, 19}) { if(argc > 3 && atoi(argv[3]) != st) continue; feat.cStyle = st; for(int m = 0; m < HM_COUNT; m++) { feat.hModel = m; snprintf(b, sizeof(b), "m_%d_%d", st, m); clockShot(b, 2); } }
  if(mode == "filme") { feat.cStyle = atoi(argv[3]); const int step = atoi(argv[5]); for(int i = 0; i < 3; i++) { simMillis += step; clockDraw(); } for(int i = 0; i < atoi(argv[4]); i++) { simMillis += step; if(simMillis % 1000 < (uint32_t)step) simNow++; clockDraw(); snprintf(b, sizeof(b), "f_%03d", i); save(b); } }
  if(mode == "virada") { artDemo(); const int at[] = {500, 1500, 5200, 9300, 10900, 12600, 16000, 21000, 30000}; int k = 0, el = 0; for(int a : at) { while(el < a) { simMillis += 50; el += 50; clockDraw(); } snprintf(b, sizeof(b), "v_%d", k++); save(b); } }
  return 0;
}
