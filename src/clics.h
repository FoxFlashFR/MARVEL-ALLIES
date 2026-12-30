// Bruitages du lanceur, fabriques au demarrage (aucun fichier) : style comics, courts et doux.
#pragma once
#include <math.h>
#include <vector>
enum { fxSurvol, fxValider, fxRetour, fxPage, fxOnglet, fxCurseur, fxSauver, fxJouer, fxNb };
static std::vector<float> g_fx[fxNb];
static void FabriquerFx() {
  const int F = 48000; const float P = 6.2831853f; unsigned al = 777; auto Al = [&] { al = al * 1664525u + 1013904223u; return (int)al / 2147483648.f; };
  // glisse : note qui va de f0 a f1 ; souffle : bruit filtre qui balaie
  auto Glisse = [&](int q, float quand, float f0, float f1, float vite, float amp, float chute, float dur, float harm = 0) { auto& v = g_fx[q]; double ph = 0; int d = (int)(quand * F), n = (int)(dur * F); if ((int)v.size() < d + n) v.resize(d + n); for (int i = 0; i < n; ++i) { float t = i / (float)F, f = f1 + (f0 - f1) * expf(-t * vite); ph += f / F; float e = amp * expf(-t * chute) * (t < .0015f ? t / .0015f : 1) * (n - i < 240 ? (n - i) / 240.f : 1), s = sinf(P * (float)fmod(ph, 1.0)); if (harm) s += harm * sinf(P * (float)fmod(ph * 2, 1.0)) * expf(-t * chute); v[d + i] += s * e; } };
  auto Souffle = [&](int q, float quand, float f0, float f1, float amp, float pic, float dur, float res) { auto& v = g_fx[q]; int d = (int)(quand * F), n = (int)(dur * F); if ((int)v.size() < d + n) v.resize(d + n); float a = 0, b = 0; for (int i = 0; i < n; ++i) { float u = i / (float)n, f = f0 * powf(f1 / f0, u), k = 2 * sinf(3.14159f * f / F); b += k * a; float h = Al() - b - res * a; a += k * h; float e = u < pic ? u / pic : (1 - u) / (1 - pic); v[d + i] += a * amp * e * e; } };
  Glisse(fxSurvol, 0, 2100, 1250, 160, .50f, 130, .045f); Souffle(fxSurvol, 0, 5200, 3000, .25f, .05f, .018f, .8f);
  Glisse(fxValider, 0, 900, 260, 75, .75f, 34, .13f, .25f); Souffle(fxValider, 0, 3800, 1200, .55f, .04f, .035f, .7f); Glisse(fxValider, .045f, 1180, 1240, 40, .22f, 38, .11f);  // « pok ! »
  Glisse(fxRetour, 0, 620, 170, 30, .70f, 26, .16f, .2f); Souffle(fxRetour, 0, 2200, 500, .35f, .05f, .07f, .8f);
  Souffle(fxPage, 0, 900, 5200, .85f, .62f, .15f, .55f); Glisse(fxPage, .10f, 380, 120, 45, .70f, 26, .15f); Souffle(fxPage, .10f, 3000, 700, .40f, .05f, .05f, .7f);  // page de BD qu'on tourne
  Souffle(fxOnglet, 0, 500, 3800, .95f, .70f, .22f, .5f); Glisse(fxOnglet, .16f, 230, 62, 26, .95f, 13, .32f, .15f); Souffle(fxOnglet, .16f, 2600, 300, .70f, .03f, .11f, .7f);
  Glisse(fxCurseur, 0, 1500, 1150, 200, .45f, 170, .030f);
  Glisse(fxSauver, 0, 784, 784, 1, .45f, 13, .30f, .35f); Glisse(fxSauver, .085f, 1174.7f, 1174.7f, 1, .50f, 9, .45f, .35f); Glisse(fxSauver, .085f, 2349.3f, 2349.3f, 1, .10f, 13, .35f);
  Souffle(fxJouer, 0, 400, 5000, .8f, .85f, .16f, .5f); Glisse(fxJouer, .14f, 210, 48, 24, 1.1f, 7, .75f, .12f); Souffle(fxJouer, .14f, 4200, 260, 1.2f, .02f, .26f, .75f);  // BAM !
  { const float n[] = {392, 523.25f, 659.26f, 783.99f}; for (int i = 0; i < 4; ++i) Glisse(fxJouer, .17f + .004f * i, n[i], n[i], 1, .19f, 5, .75f, .5f); }
  for (auto& v : g_fx) { float m = 0; for (float x : v) m = fmaxf(m, fabsf(x)); if (m > 0) for (float& x : v) x /= m; }
}
