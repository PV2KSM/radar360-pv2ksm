// ---- Conferidor de layout: desenha as telas novas em varios idiomas, unidades e tamanhos de dado e acusa
//      texto fora do circulo, texto por cima de texto e texto cortado com reticencias ----
#include <set>
static uint16_t inkBefore[LCD_W * LCD_H];
static uint8_t inkMap[LCD_W * LCD_H];
static std::string lintTag; static std::set<std::string> lintSeen; static int lintBad = 0, lintCut = 0, lintTexts = 0;
static std::vector<std::string> inkNames;
static void inkBegin() { memcpy(inkBefore, canvas.getBuffer(), sizeof(inkBefore)); }
static void lintSay(const char *kind, const char *a, const char *b, int px)
{
  std::string k = std::string(kind) + "|" + lintTag.substr(0, lintTag.find(' ')) + "|" + a;
  if(!lintSeen.insert(k).second) return;
  printf("  %-8s %-34s \"%s\"%s%s%s (%d px)\n", kind, lintTag.c_str(), a, b[0] ? " x \"" : "", b, b[0] ? "\"" : "", px);
}
static void inkEnd(const char *s)
{
  const uint16_t *b = (const uint16_t *)canvas.getBuffer();
  int out = 0, hit = 0; const char *who = ""; lintTexts++;
  inkNames.push_back(s); const uint8_t id = (uint8_t)min((size_t)250, inkNames.size());
  for(int y = 0, i = 0; y < LCD_H; y++) for(int x = 0; x < LCD_W; x++, i++)
    if(b[i] != inkBefore[i])
    {
      const float dx = x + 0.5f - 180, dy = y + 0.5f - 180;
      if(dx * dx + dy * dy > 177.0f * 177) out++;   // 3 px de folga ate a borda do vidro
      if(inkMap[i] && inkMap[i] != id) { hit++; who = inkNames[inkMap[i] - 1].c_str(); }
      for(int v = -1; v <= 1; v++) for(int u = -1; u <= 1; u++) { const int X = x + u, Y = y + v; if((unsigned)X < 360 && (unsigned)Y < 360 && !inkMap[Y * 360 + X]) inkMap[Y * 360 + X] = id; }
    }
  if(out > 1) { lintBad++; lintSay("FORA", s, "", out); }
  if(hit > 2) { lintBad++; lintSay("BATE", s, who, hit); }
  if(strlen(s) > 3 && !strcmp(s + strlen(s) - 3, "…")) { lintCut++; lintSay("corta", s, "", 0); }
}
static bool lintSave = false;
static void shot(const char *name, std::function<void()> draw)
{
  memset(inkMap, 0, sizeof(inkMap)); inkNames.clear(); gfxLayerDrop(); lintTag = std::string(name) + " " + (uiLang == 0 ? "en" : uiLang == 1 ? "pt" : "es") + (feat.uTemp ? " F" : " C");
  gfxInkBegin = inkBegin; gfxInkEnd = inkEnd;
  draw();
  gfxInkBegin = nullptr; gfxInkEnd = nullptr;
  if(lintSave) { std::string n = std::string("n_") + name; save(n.c_str()); }
}

static std::string bigWeather(int code, float t, int kind)
{
  // kind 1: frio negativo de 2 digitos, vento forte; kind 2: muito quente (3 digitos em °F)
  std::string j = weatherJson(code, t, 24, false); (void)kind; return j;
}

static void allScreens(const char *sfx, bool details)
{
  auto N = [&](const char *a) { static char b[80]; snprintf(b, sizeof(b), "%s%s", a, sfx); return b; };
  simMillis += 5000;
  for(int st : {(int)CLK_REAL, (int)CLK_CHRONO, (int)CLK_XMAS}) { feat.cStyle = st; simScreen = SCR_CLOCK; shot(N(st == CLK_REAL ? "relogio_ceu" : st == CLK_CHRONO ? "relogio_crono" : "relogio_natal"), [] { clockDraw(); }); }
  // relogios animados; as palhetas aceitam qualquer texto (cada letra e um cartao)
  for(int st = CLK_NEWYEAR; st < CLK_COUNT; st++) { feat.cStyle = st; char z[40]; snprintf(z, sizeof(z), "relogio_%d%s", st, sfx); shot(z, [] { clockDraw(); }); }
  feat.cStyle = CLK_REAL;
  simScreen = SCR_WX_NOW; shot(N("agora"), [] { weatherDrawNow(); });
  simScreen = SCR_WX_HOURS; shot(N("horas"), [] { weatherDrawHours(); });
  simScreen = SCR_WX_DAYS; shot(N("dias"), [] { weatherDrawDays(); });
  if(!details) return;
  simScreen = SCR_WX_RADAR; simMillis += 700; shot(N("chuva"), [] { weatherDrawRadar(); });
  simScreen = SCR_FLIGHTS; shot(N("voos"), [] { flightsDraw(); });
  {
    // origem e destino no mapa: uma consulta por vez, do mais perto para o mais longe
    const uint8_t sz = feat.fSize, lk = feat.fLook; feat.fRoute = true;
    for(int k = 0; k < 30; k++) { simMillis += 1600; flightsWork(); }
    for(int look = 0; look < 2; look++) for(int z = 0; z < 4; z++)
    { feat.fLook = look; feat.fSize = z; char q[40]; snprintf(q, sizeof(q), "voos_rota%d_%d%s", look, z, sfx); shot(q, [] { flightsDraw(); }); }
    feat.fRoute = false; feat.fSize = sz; feat.fLook = lk;
  }
  shot(N("codigo"), [] { codeDraw("408813", 263); });
  shot(N("codigo_segura"), [] { canvas.fillScreen(0); codeHintDraw(4200, 10000); });
  feat.fStyle = VIEW_PLAIN; shot(N("voos_semmapa"), [] { flightsDraw(); }); feat.fStyle = VIEW_DARK;
  flightsLongPress(); flightsWork(); for(int k = 0; k < 4; k++) { char z[40]; snprintf(z, sizeof(z), "voo_ficha%d%s", k, sfx); shot(z, [] { flightsDraw(); }); flightsShortPress(); flightsWork(); } flightsClose();
  simScreen = SCR_PHOTOS; feat.pStyle = PCLK_THIN; photosOpen(); shot(N("fotos"), [] { photosDraw(); });
  simScreen = SCR_NEWS; for(int k = 0; k < 4; k++) { char z[40]; snprintf(z, sizeof(z), "noticias%d%s", k, sfx); shot(z, [] { newsDraw(); }); newsStep(1); }
  newsLongPress(); shot(N("noticias_qr"), [] { newsDraw(); }); newsShortPress();
  simScreen = SCR_DMR; shot(N("dmr"), [] { dmrDraw(); }); dmrLongPress(); shot(N("dmr_lista"), [] { dmrDraw(); }); dmrLongPress();
  simScreen = SCR_HORO; for(int s = 0; s < 12; s++) { feat.hSigns = 1 << s; horoOpen(); char z[40]; snprintf(z, sizeof(z), "horo%02d%s", s, sfx); shot(z, [] { horoDraw(); }); }
  simScreen = SCR_MOON; moonOpen(); shot(N("lua"), [] { moonDraw(); }); moonLongPress(); shot(N("lua_fases"), [] { moonDraw(); }); moonLongPress();
  simScreen = SCR_PC; feat.pcStyle = 3; for(int k = 0; k < 30; k++) { simMillis += 60; pcDraw(); } shot(N("pc"), [] { pcDraw(); }); pcLongPress(); shot(N("pc_grafico"), [] { pcDraw(); }); pcLongPress();
  simScreen = SCR_NETWORK; for(int k = 0; k < 90; k++) { simMillis += 1001; netViewTick(); } shot(N("rede"), [] { netViewDraw(); }); shot(N("rede_aparelhos"), [] { netViewDevices(0); });
  simScreen = SCR_QUOTES; feat.qStyle = 2; for(int k = 0; k < feat.qCount; k++) { char z[40]; snprintf(z, sizeof(z), "cotacao%d%s", k, sfx); shot(z, [] { quotesDraw(); }); simMillis += 61000; quotesTick(); }
  quotesLongPress(); shot(N("cotacoes_lista"), [] { quotesDraw(); }); quotesLongPress();
  simScreen = SCR_WIFI; wifiOpen(); for(int k = 0; k < 14; k++) { simMillis += 9000; wifiWork(); wifiDraw(); } shot(N("wifi"), [] { wifiDraw(); }); wifiToggle(); shot(N("wifi_lista"), [] { wifiDraw(); }); wifiToggle();
}

static int lint(bool saveAll)
{
  lintSave = saveAll; feat.autoDates = false;
  auto rd = [](const char *f) { std::ifstream in(simDir + "/data/" + f, std::ios::binary); std::stringstream ss; ss << in.rdbuf(); return ss.str(); };
  overrideData["json/last"] = rd("quotes_last.json"); overrideData["json/daily"] = rd("quotes_daily.json");
  feat.scrQuotes = feat.scrWifi = feat.scrPc = true; feat.pFade = false; feat.pWxPop = false; feat.nUrgent = false; strlcpy(feat.pcHost, "192.168.0.10", sizeof(feat.pcHost));
  feat.fStyle = VIEW_DARK; feat.wCards = true;
  quotesBegin(); quotesOpen(); for(int i = 0; i < 5; i++) quotesWork();
  pcOpen(); for(int k = 0; k < 34; k++) { overrideData["data.json"] = lhmJson(k); simMillis += 2001; pcWork(); }
  simScreen = SCR_FLIGHTS; flightsOpen(); flightsWork(); flightsSimMap(fakeMap(false, false, false), VIEW_DARK);
  weatherWork(); fakeRadar(false);
  simScreen = SCR_NEWS; newsOpen(); newsWork();
  simScreen = SCR_DMR; for(int k = 0; k < 4; k++) { dmrOpen(); dmrWork(); }
  for(uint8_t l : {1, 0, 2}) for(int f = 0; f < 2; f++) { uiLang = l; feat.uTemp = f; feat.uWind = f ? 1 : 0; allScreens((std::string(l == 0 ? "_en" : l == 1 ? "_pt" : "_es") + (f ? "F" : "")).c_str(), true); }
  // extremos: frio, calor, vento de 3 digitos, todas as condicoes, meia-noite e nome de cidade comprido
  feat.uWind = 2;
  const int codes[] = {0, 2, 3, 45, 55, 65, 75, 82, 95, 99}; const float temps[] = {-28, -4, 12, 31, 46};
  for(uint8_t l : {0, 1, 2}) for(int c = 0; c < 10; c++) for(int t = 0; t < 5; t++)
  {
    uiLang = l; feat.uTemp = (c + t) & 1; feat.uWind = (c + t) % 4; strlcpy(feat.place, t & 1 ? "Presidente Prudente Municipal" : "Reykjavík", sizeof(feat.place));
    simNow = local(2026, 9, 23 + (t % 2), (c * 5 + t * 3) % 24, 58, 59);
    overrideData["open-meteo"] = bigWeather(codes[c], temps[t], 0); featGen++; simMillis += 3600000; weatherWork(); simMillis += 5000;
    char s[32]; snprintf(s, sizeof(s), "_x%d_%d", codes[c], (int)temps[t]); allScreens(s, false);
  }
  // modelos da hora em cada fundo, em horas que mudam a largura e a posicao dos textos
  const int hm[][2] = {{0, 0}, {5, 27}, {12, 0}, {13, 45}, {17, 32}, {18, 29}, {20, 8}, {21, 21}, {23, 57}};
  for(uint8_t l : {0, 1, 2}) for(int st : {0, 14, 15, 16, 17, 18, 19}) for(int m = 0; m < HM_COUNT; m++) for(const auto &h : hm)
  {
    uiLang = l; feat.uTemp = l == 0; feat.cStyle = st; feat.hModel = m; simNow = local(2026, 9, 23, h[0], h[1], 44); simMillis += 61000;
    char z[40]; snprintf(z, sizeof(z), "hora_f%d_m%d_%02d%02d", st, m, h[0], h[1]); simScreen = SCR_CLOCK; shot(z, [] { clockDraw(); });
  }
  // contagem e virada do ano
  feat.hModel = 0; for(uint8_t l : {0, 1, 2}) { uiLang = l; simNow = local(2026, 12, 30, 9, 1, 0); artDemo(); for(int k = 0; k < 30; k++) { simMillis += 1000; char z[32]; snprintf(z, sizeof(z), "virada%d", k); shot(z, [] { clockDraw(); }); } simMillis += 20000; }
  overrideData.erase("open-meteo");
  printf("%d textos conferidos: %d com problema, %d cortados com reticencias\n", lintTexts, lintBad, lintCut);
  return lintBad;
}
