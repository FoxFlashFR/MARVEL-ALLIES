// Spider-Man : interface aux bonnes proportions sur un ecran large. Le jeu range ses projections dans trois vues refaites a chaque image (0x821CA2F0).
#ifdef BANC
#include "trace.inc"
#endif
namespace vues {
typedef void (*Fn)(uint64_t* c, BYTE* m);
static Fn g_vraiVues; static float g_k = 1;
struct Corresp { uint64_t inv; Fn f; };
static const Corresp* g_corr;
static Fn Fonction(uint32_t a) { for (const Corresp* c = g_corr; c && c->f; ++c) if (c->inv == a) return c->f; return 0; }
static float Lire(BYTE* p) { uint32_t v; memcpy(&v, p, 4); v = __builtin_bswap32(v); float f; memcpy(&f, &v, 4); return f; }
static void Ecrire(BYTE* p, float f) { uint32_t v; memcpy(&v, &f, 4); v = __builtin_bswap32(v); memcpy(p, &v, 4); }
static volatile int g_noter; static bool g_menu, g_tout; static BYTE *g_pres; static int g_nb;
// remplace, dans la fonction « ou », l'appel a « quoi » par un appel a la notre
static Fn Remplacer(uint32_t ou, uint32_t quoi, Fn f, int n = 0) {
  BYTE *o = (BYTE*)(void*)Fonction(ou), *q = (BYTE*)(void*)Fonction(quoi); if (!o || !q) return 0; if (!g_pres && !(g_pres = Proche(o))) return 0;
  for (int i = 0; i < 20000; ++i) if (o[i] == 0xe8) { int32_t r; memcpy(&r, o + i + 1, 4); if (o + i + 5 + r != q || n--) continue;
    BYTE* s = g_pres + 16 * g_nb++; BYTE j[14] = {0xff, 0x25, 0, 0, 0, 0}; memcpy(j + 6, &f, 8); memcpy(s, j, 14); r = (int32_t)(s - (o + i + 5)); return Poser(o + i + 1, (BYTE*)&r, 4) ? (Fn)(void*)q : 0; }
  return 0;
}
static void Dire(const char* n, BYTE* p) { char b[400]; int k = 0; for (int i = 0; i < 16; ++i) k += snprintf(b + k, 400 - k, "%.5g%s", Lire(p + 4 * i), i % 4 == 3 ? " | " : " "); Journal("vue %s : %s", n, b); }
static void Tour(); static void Rythme();
static void Vues(uint64_t* c, BYTE* m) {
  Rythme(); Tour(); g_vraiVues(c, m); static int n; const uint32_t v[3] = {0x824FCD00, 0x824FCD50, 0x824FCDA0}; 
#ifdef BANC
  char e[64] = {}; if (FILE* f = fopen("marvel-allies\\essai.txt", "r")) { fgets(e, 64, f); fclose(f); }
#else
  static const char e[] = "C";
#endif
 
  if (0 && ++n == 200) for (int i = 0; i < 3; ++i) { char t[2] = {(char)('A' + i), 0}; Dire(t, m + v[i] - 0x10); Dire(t, m + v[i]); }
  static int fait; g_tout = strchr(e, 'E'); if (strchr(e, 'V')) Ecrire(m + 0x824F2364, .8f); if (strchr(e, 'D') || g_tout) { if (!fait) { fait = 1; g_noter = 60; } } else fait = 0;
  g_menu = strchr(e, 'C') != 0;
  for (int i = 0; i < 3; ++i) if (strchr(e, 'A' + i)) for (int l = 0; l < 4; ++l) Ecrire(m + v[i] + 16 * l, Lire(m + v[i] + 16 * l) * g_k);
}
static uint32_t Mot(BYTE* p) { uint32_t v; memcpy(&v, p, 4); return __builtin_bswap32(v); }
static Fn g_v1, g_v2; 
static void Paquet(BYTE* m, uint32_t p, const char* d) {
  char b[900]; int k = 0; for (int i = 0; i < 14; ++i) k += snprintf(b + k, 900 - k, "%08x ", Mot(m + p + 4 * i)); Journal("%s %08x : %s", d, p, b);
  for (int i = 0; i < 14; ++i) { uint32_t q = Mot(m + p + 4 * i); if ((q >= 0x40000000 && q < 0x50000000) || (q >= 0x82500000 && q < 0x82800000)) { k = 0; for (int j = 0; j < 20; ++j) { uint32_t w = Mot(m + q + 4 * j); float f; memcpy(&f, &w, 4); k += fabsf(f) > 1e-4 && fabsf(f) < 1e5 ? snprintf(b + k, 900 - k, "%.4g ", f) : snprintf(b + k, 900 - k, "%08x ", w); } Journal("   +%02x %08x : %s", i * 4, q, b); } }
}
// Les fonds d'ecran (un grand carre, ou plusieurs qui se touchent d'un bord a l'autre) continuent de remplir toute la largeur, les decors poses contre un bord restent contre ce bord, tout le reste garde ses proportions au centre.
struct Bout { float a, b, s, x; BYTE* t; uint32_t w; }; static std::vector<Bout> g_bouts; static float g_z; static std::map<uint32_t, std::pair<float, float>> g_faits;
static void Bouger(const Bout& e, float s, float x) { Ecrire(e.t, s); Ecrire(e.t + 0x30, x); g_faits[e.w] = {s, x}; }
static void Tour() { g_bouts.clear(); }  // nouvelle suite d'elements a la meme profondeur
static void Placer() {  // a chaque element de plus, on replace toute la suite : elle peut etre la derniere de l'image
  auto v = g_bouts; std::sort(v.begin(), v.end(), [](const Bout& x, const Bout& y) { return x.a < y.a; });
  float d = v[0].b; for (auto& e : v) if (e.a <= d + 2) d = std::max(d, e.b); bool fond = v[0].a <= -420 && d >= 420; const float p = 427 / g_k - 427;
  for (auto& e : g_bouts) if (fond) Bouger(e, e.s / g_k, e.x / g_k); else if (e.b - e.a >= 90 && e.a <= -420) Bouger(e, e.s, e.x - p); else if (e.b - e.a >= 90 && e.b >= 420) Bouger(e, e.s, e.x + p); else { Bouger(e, e.s, e.x); g_faits.erase(e.w); }
}
static void Element(BYTE* m, uint32_t p) {
  uint32_t w = Mot(m + p + 0x18), v = Mot(m + p + 0x20); if (w < 0x40000000 || v < 0x40000000 || w >= 0x80000000 || v >= 0x80000000) return; BYTE* t = m + w; float z = Lire(t + 0x38); if (z != g_z) { Tour(); g_z = z; }
  if (Lire(m + v + 0x20) != -50 || Lire(m + v + 0x24) != 50 || fabsf(Lire(t + 4)) > 1e-3f || fabsf(Lire(t + 16)) > 1e-3f) return;
  float s = Lire(t), x = Lire(t + 0x30), d = 50 * fabsf(s); auto i = g_faits.find(w); if (i != g_faits.end() && i->second.first == s && i->second.second == x) return;
  if (g_faits.size() > 4000) g_faits.clear(); Bout e = {x - d, x + d, s, x, t, w};
  if (e.a <= -420 && e.b >= 420) Bouger(e, s / g_k, x / g_k); else if (100 * fabsf(Lire(t + 20)) >= 40) { g_bouts.push_back(e); Placer(); }
}
// Cadence : le jeu mesure lui-meme le temps ecoule entre deux images, seul l'affichage le tenait a 60. On le libere (comme saulob dans les autres jeux) et on regle le rythme ici.
static Fn g_vraiEnvoi; static bool g_libre; static volatile bool g_tenu;
static void Envoi(uint64_t* c, BYTE* m) {
#ifdef BANC
  static int n; if (++n < 4 || n == 1500 || n == 3000) Journal("envoi %d : %08x libre %d a %lu ms", n, (uint32_t)c[0], g_libre, GetTickCount());
#endif
  if (g_libre) c[0] &= ~0xF00ull; g_vraiEnvoi(c, m); }
static void Rythme() {
  int n = g_cadence; g_libre = n == 0 || n > 60 || g_tenu; /* g_tenu : descendu en route, le rythme reste le notre */ if (!g_libre) return; if (!n) return; static LARGE_INTEGER q; static int64_t but; static HANDLE h; LARGE_INTEGER t; if (!q.QuadPart) { QueryPerformanceFrequency(&q); h = CreateWaitableTimerExW(0, 0, 2, TIMER_ALL_ACCESS); }
  QueryPerformanceCounter(&t); int64_t p = q.QuadPart / n; if (t.QuadPart - but > p) { but = t.QuadPart + p; return; }
  int64_t r = but - t.QuadPart - q.QuadPart / 1000; if (r > 0) { LARGE_INTEGER d; d.QuadPart = -(r * 10000000 / q.QuadPart); if (h && SetWaitableTimer(h, &d, 0, 0, 0, FALSE)) WaitForSingleObject(h, 100); else Sleep((DWORD)(r * 1000 / q.QuadPart)); }
  for (;;) { QueryPerformanceCounter(&t); if (t.QuadPart >= but) break; YieldProcessor(); } but += p;
}
static bool Menu(BYTE* m, uint64_t v) { return g_menu && (uint32_t)v == Mot(m + 0x82542E9C); }
static void Un(uint64_t* c, BYTE* m) { if (g_tout && g_noter > 0) { --g_noter; Journal("vue %08x cam %08x", (uint32_t)c[31], Mot(m + (uint32_t)c[31] + 0x50)); Paquet(m, (uint32_t)c[30], "un"); } if (Menu(m, c[31])) { if (g_noter > 0) { --g_noter; Paquet(m, (uint32_t)c[30], "un"); } Element(m, (uint32_t)c[30]); } g_v1(c, m); }
#ifdef BANC  // BANDES
static void Voir(uint64_t* c, BYTE* m, const char* t) { static int n; uint32_t v = (uint32_t)c[28], o = (uint32_t)c[30], p = Mot(m + o + 8); if (Mot(m + v + 0x50) != 0x824FCCF0 || n > 60) return; uint32_t q = Mot(m + p + 0x20); float h = Lire(m + q + 0x20 + 16); if (fabsf(h - 58.3f) > 1 && fabsf(h - 480) > 1) return; ++n; Journal("bande %s vue %08x n %u q %08x : %.1f %.1f / %.1f %.1f / %.1f %.1f / %.1f %.1f", t, v, Mot(m + o + 4), q, Lire(m + q + 32), Lire(m + q + 36), Lire(m + q + 44), Lire(m + q + 48), Lire(m + q + 56), Lire(m + q + 60), Lire(m + q + 68), Lire(m + q + 72)); }
#endif
static void Lot(uint64_t* c, BYTE* m) {
#ifdef BANC
  Voir(c, m, "lot");
#endif
  if (g_tout && g_noter > 0) { uint32_t v = (uint32_t)c[28], q = Mot(m + v + 0x50), o = (uint32_t)c[30]; if (q == 0x824FCCF0 || q == 0x824FCD40 || q == 0x824FCD90) { --g_noter; Journal("vue %08x cam %08x", v, q); Paquet(m, Mot(m + o + 8), " p"); } }
  if (Menu(m, c[28])) { uint32_t o = (uint32_t)c[30], n = Mot(m + o + 4), p = Mot(m + o + 8); if (g_noter > 0) Journal("lot %08x : %u, calque %u", o, n, (uint32_t)c[4]); for (uint32_t i = 0; i < n && i < 512; ++i) { if (g_noter > 0 && i < 4) { --g_noter; Paquet(m, p + 0x38 * i, " p"); } Element(m, p + 0x38 * i); } }
  g_v2(c, m);
}
static void Installer(const BYTE* conf) {
#ifdef BANC
  CloseHandle(CreateThread(0, 0, trace::Poser1, 0, 0, 0));
#endif
  g_corr = *(const Corresp**)(conf + 16); if (g_fmt > 0) g_k = 16 / 9.f / g_fmt; g_vraiVues = Remplacer(0x821CAA20, 0x821CA2F0, Vues); g_v1 = Remplacer(0x820F2E58, 0x820F2DC0, Un); g_v2 = Remplacer(0x820F2EB0, 0x820F2DC0, Lot); char f[16] = "60"; if (!Reglage(kReg, "mua_frame_rate", f, 16)) Reglage(kComm, "mua_frame_rate", f, 16); g_cadence = atoi(f); g_vraiEnvoi = Remplacer(0x82253200, 0x82469228, Envoi); Journal("spiderman : cadence %d (%d)", (int)g_cadence, !!g_vraiEnvoi); if (!g_v1 || !g_v2) Journal("vues : %d %d", !!g_v1, !!g_v2); Journal("spiderman : vues %d (%.3f)", g_vraiVues != 0, g_k);
}
}
