// Bruitage du succes, fabrique au demarrage (aucun fichier) : souffle, BAM, trois notes de cloche, tintement. Calé sur l'animation : icone 0-0,34 s, etoile des points a 0,55 s.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <vector>
static std::vector<uint8_t> Bruit(float volume) {
  const int F = 44100, N = F * 19 / 10; const float P = 6.2831853f; std::vector<float> g(N), d(N); unsigned al = 12345; auto Al = [&] { al = al * 1664525u + 1013904223u; return (int)al / 2147483648.f; };
  float b1 = 0, b2 = 0, lp = 0; double ph = 0;
  for (int i = 0; i < N; ++i) {
    float t = i / (float)F, s = 0;
    if (t < .17f) { float u = t / .17f, f = 500 + 3800 * u * u, k = 2 * sinf(3.14159f * f / F); b2 += k * b1; float h = Al() - b2 - .55f * b1; b1 += k * h; s += b1 * .34f * u * u * (u > .93f ? (1 - u) / .07f : 1); }  // souffle qui monte
    float a = t - .16f; if (a >= 0 && a < .5f) { float f = 52 + 135 * expf(-a * 26); ph += f / F; s += sinf(P * (float)ph) * .80f * expf(-a * 11) * (a < .003f ? a / .003f : 1); lp += (Al() - lp) * .28f; s += lp * .75f * expf(-a * 38); }  // BAM
    g[i] += s; d[i] += s;
  }
  auto Cloche = [&](float quand, float f, float amp, float chute, float pan) {
    for (int i = (int)(quand * F); i < N; ++i) { float a = i / (float)F - quand, at = a < .004f ? a / .004f : 1, m = sinf(P * f * 2 * a) * 1.5f * expf(-a * 9), v = (sinf(P * f * a + m) + .35f * sinf(P * f * 2 * a) * expf(-a * 6) + .16f * sinf(P * f * 3.01f * a) * expf(-a * 10)) * amp * at * expf(-a * chute); g[i] += v * (1 - pan); d[i] += v * (1 + pan); }
  };
  Cloche(.29f, 523.25f, .20f, 5.5f, -.25f); Cloche(.38f, 659.26f, .20f, 5.5f, .15f); Cloche(.47f, 783.99f, .22f, 4.2f, -.10f); Cloche(.57f, 1046.5f, .25f, 3.4f, .10f); Cloche(.57f, 523.25f, .12f, 3.4f, 0);  // do mi sol do
  Cloche(.63f, 2093.f, .060f, 6, .45f); Cloche(.69f, 2637.f, .050f, 6.5f, -.45f); Cloche(.75f, 3135.96f, .040f, 7, .30f);  // tintement
  for (auto* v : {&g, &d}) { std::vector<float> e(N); int r[3] = {v == &g ? 1427 : 1511, v == &g ? 2203 : 2087, v == &g ? 3109 : 3251}; for (int q : r) { std::vector<float> l(N); for (int i = 0; i < N; ++i) { l[i] = (*v)[i] + (i >= q ? l[i - q] * .52f : 0); if (i >= q) e[i] += l[i - q]; } } for (int i = 0; i < N; ++i) (*v)[i] += e[i] * .085f; }  // petite salle
  float mx = 0; for (int i = 0; i < N; ++i) { float f = i > N - F / 4 ? (N - i) / (F / 4.f) : 1; g[i] = tanhf(g[i] * f * 1.15f); d[i] = tanhf(d[i] * f * 1.15f); if (fabsf(g[i]) > mx) mx = fabsf(g[i]); if (fabsf(d[i]) > mx) mx = fabsf(d[i]); }
  std::vector<uint8_t> w(44 + N * 4); auto M = [&](int o, uint32_t x, int n) { memcpy(&w[o], &x, n); }; memcpy(&w[0], "RIFF", 4); M(4, 36 + N * 4, 4); memcpy(&w[8], "WAVEfmt ", 8); M(16, 16, 4); M(20, 1, 2); M(22, 2, 2); M(24, F, 4); M(28, F * 4, 4); M(32, 4, 2); M(34, 16, 2); memcpy(&w[36], "data", 4); M(40, N * 4, 4);
  for (int i = 0; i < N; ++i) { int16_t a = (int16_t)(g[i] / mx * volume * 32767), b = (int16_t)(d[i] / mx * volume * 32767); memcpy(&w[44 + 4 * i], &a, 2); memcpy(&w[46 + 4 * i], &b, 2); }
  return w;
}
