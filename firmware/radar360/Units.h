#pragma once
// Unidades escolhidas pelo usuario. Os dados ficam sempre em Celsius e km/h; so o texto muda.
#include <Arduino.h>
#include <math.h>
#include "Feat.h"
#include "Lang.h"

inline int uT(float c) { return (int)lroundf(feat.uTemp == 1 ? c * 1.8f + 32 : c); }
inline const char *uTsym() { return feat.uTemp == 1 ? "°F" : "°C"; }
inline void uWind(char *b, size_t n, float kmh)
{
  switch(feat.uWind)
  {
    case 1: snprintf(b, n, "%d mph", (int)lroundf(kmh * 0.62137f)); break;
    case 2: { const int d = (int)lroundf(kmh / 0.36f); snprintf(b, n, "%d%c%d m/s", d / 10, uiLang == LANG_EN ? '.' : ',', d % 10); break; }
    case 3: snprintf(b, n, T("%d kt", "%d nós", "%d kt"), (int)lroundf(kmh / 1.852f)); break;
    default: snprintf(b, n, "%d km/h", (int)lroundf(kmh)); break;
  }
}
