// ---------------------------------------------------------------- images reellement envoyees a l'ecran, palier regulier et compteur
#include <dxgi.h>
#include "regul.h"
static bool g_regule = true;  // le palier regulier n'est regle que pour Ultimate Alliance 2 ; les autres jeux gardent leur cadence et sont seulement mesures
static const wchar_t *g_monExe = L"marvel_ultimate_alliance_mua2.exe", *g_monDos = L"mua2"; static const wchar_t* FicJeu() { static wchar_t p[90]; swprintf(p, 90, L"user_data\\%ls\\game_settings.toml", g_monDos); return p; }
static struct { double t[512], ecart[512]; volatile long n; double q; volatile float fps, bas1, ms, regul, gpu, possible; volatile int hz, vrr, palier, x2, reel, sur, var; volatile unsigned rafr[128]; volatile long nr; } g_im;
static double Temps() { static double f; LARGE_INTEGER v; if (!f) { QueryPerformanceFrequency(&v); f = 1.0 / v.QuadPart; } QueryPerformanceCounter(&v); return v.QuadPart * f; }
static bool Variable() { return g_im.var != 0; }
static void Bilan(double t) {  // sur la derniere seconde (images par seconde) et les 4 dernieres (regularite, 1 % bas)
  static double fait; if (t - fait < .25) return; fait = t; long n = g_im.n; static float e[512]; int m = 0, s = 0; double som = 0;
  for (long i = n - 1; i >= 0 && i > n - 512; --i) { double a = t - g_im.t[i & 511]; if (a > 4) break; float x = (float)g_im.ecart[i & 511]; if (a <= 1) som += x, ++s; e[m++] = x; }
  if (s < 2 || som <= 0) return; g_im.fps = (float)(s / som); g_im.ms = (float)(1000 * som / s); if (m < 20) return;
  for (int i = 1; i < m; ++i) { float x = e[i]; int j = i; for (; j && e[j - 1] < x; --j) e[j] = e[j - 1]; e[j] = x; } int q = m / 100 + 1; float g = 0; for (int i = 0; i < q; ++i) g += e[i]; g_im.bas1 = q / g;
  // regularite : part des images restees a l'ecran aussi longtemps que les autres. Frequence fixe : en rafraichissements entiers ; G-SYNC : a 15 % pres.
  float med = e[m / 2]; int ok = 0; long nr = g_im.nr;
  if (!Variable() && nr >= 60) { int h[9] = {}, tot = 0, mx = 0; for (long i = nr - 1; i > nr - 120 && i >= 0; --i) { unsigned r = g_im.rafr[i & 127]; ++h[r > 8 ? 8 : r]; ++tot; } for (int k : h) if (k > mx) mx = k; g_im.regul = 100.f * mx / tot; }
  else { for (int i = 0; i < m; ++i) ok += e[i] > med * .85f && e[i] < med * 1.15f; g_im.regul = 100.f * ok / m; }
}
// Processeur, memoire vive et memoire de la carte : tout le PC, comme dans le Gestionnaire des taches. Lus une fois par seconde.
static struct { volatile float cpu, ram, ramT, vram, vramT; } g_pc;
static void LirePc() {
  static ULONGLONG a[3]; ULONGLONG v[3]; auto T = [](const FILETIME& f) { return (ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime; }; FILETIME i, k, u;
  if (GetSystemTimes(&i, &k, &u)) { v[0] = T(i); v[1] = T(k); v[2] = T(u); double tot = (double)(v[1] - a[1] + v[2] - a[2]), lib = (double)(v[0] - a[0]); if (a[1] && tot > 0) { float c = (float)(100 * (1 - lib / tot)); g_pc.cpu = c < 0 ? 0 : c > 100 ? 100 : c; } memcpy(a, v, sizeof a); }
  MEMORYSTATUSEX m; m.dwLength = sizeof m; const float G = 1073741824.f; if (GlobalMemoryStatusEx(&m)) { g_pc.ramT = m.ullTotalPhys / G; g_pc.ram = (m.ullTotalPhys - m.ullAvailPhys) / G; }
  float o, t; if (nv::Memoire(&o, &t)) { g_pc.vram = o; g_pc.vramT = t; }
}
static IDXGIOutput* volatile g_sortie;
// Frequence reelle de l'ecran, mesuree sur ses rafraichissements : avec le G-SYNC elle suit le jeu, sinon elle reste fixe. (Plus sur que ce que dit le pilote.)
static int Mesurer() {
  IDXGIOutput* o = g_sortie; if (!o) return 0; if (o->WaitForVBlank() != S_OK) return 0; double t = Temps(); int n = 0; while (n < 40 && Temps() - t < .4) { if (o->WaitForVBlank() != S_OK) return 0; ++n; } t = Temps() - t; return n > 4 && t > 0 ? (int)(n / t + .5) : 0;
}
// Blocages : chaque image restee plus d'un dixieme de seconde est notee dans le journal, avec ce que le programme faisait pendant ce temps (lecture du disque, calculs),
// pour savoir ce qui la retient. Releve ici en memoire ; ecrit par Suivi, hors du fil de l'image.
namespace blocage {
struct Un { double t, duree, lu, ecrit, calc; bool devant; }; static Un g_u[32]; static volatile long g_n; static double g_debut;
static void Image(double t, double ecart) {
  static ULONGLONG a[3]; IO_COUNTERS io = {}; FILETIME c, x, k, u; if (!g_debut) g_debut = t; if (!GetProcessIoCounters(GetCurrentProcess(), &io) || !GetProcessTimes(GetCurrentProcess(), &c, &x, &k, &u)) return;
  auto T = [](const FILETIME& f) { return (ULONGLONG)f.dwHighDateTime << 32 | f.dwLowDateTime; }; ULONGLONG v[3] = {io.ReadTransferCount, io.WriteTransferCount, T(k) + T(u)};
  if (ecart > .1 && a[2]) { DWORD p = 0; GetWindowThreadProcessId(GetForegroundWindow(), &p); long n = g_n; g_u[n & 31] = {t - g_debut, ecart, (v[0] - a[0]) / 1048576., (v[1] - a[1]) / 1024., (v[2] - a[2]) * 1e-7 / ecart, p == GetCurrentProcessId()}; MemoryBarrier(); g_n = n + 1; }
  memcpy(a, v, sizeof a);
}
static void Ecrire() {
  static long lu; static int notes; long n = g_n; if (n - lu > 31) lu = n - 31;
  for (; lu < n; ++lu) { const Un& b = g_u[lu & 31]; if (++notes <= 150) Journal("jeu : blocage de %.0f ms a %d min %02d s%s : lu %.1f Mo, ecrit %.0f Ko, %.1f coeurs occupes", b.duree * 1000, (int)b.t / 60, (int)b.t % 60, b.devant ? "" : " (fenetre en arriere-plan)", b.lu, b.ecrit, b.calc); else if (notes == 151) Journal("jeu : blocages suivants non notes"); }
}
}
static HRESULT STDMETHODCALLTYPE Envoyer(IDXGISwapChain* sc, UINT sync, UINT f) {
  if (!g_sortie) { static int essais; if (essais < 50) { ++essais; IDXGIOutput* o = 0; if (SUCCEEDED(sc->GetContainingOutput(&o))) g_sortie = o; } }
  HRESULT r = sc->Present(sync, f); double t = Temps(); if (g_im.q > 0) { long i = g_im.n; g_im.t[i & 511] = t; g_im.ecart[i & 511] = t - g_im.q; g_im.n = i + 1; } if (g_im.q > 0) blocage::Image(t, t - g_im.q); g_im.q = t;
  static DXGI_FRAME_STATISTICS a; DXGI_FRAME_STATISTICS s = {};
  if (SUCCEEDED(sc->GetFrameStatistics(&s)) && s.PresentCount != a.PresentCount) { UINT dp = s.PresentCount - a.PresentCount, dr = s.PresentRefreshCount - a.PresentRefreshCount; if (a.PresentCount && dp < 8 && dr < 60) for (UINT k = 0; k < dp; ++k) { long i = g_im.nr; g_im.rafr[i & 127] = dp == 1 ? dr : (dr + k) / dp; g_im.nr = i + 1; } a = s; }
  Bilan(t); return r;
}
// L'original redessine l'ecran en boucle, a chaque rafraichissement, des qu'une couche d'interface existe (toujours, a cause du compteur) : la meme image part donc
// plusieurs fois, a des moments irreguliers. Ici : une image du jeu = un envoi.
static void Ecran() {
  HMODULE m = GetModuleHandleW(L"rexruntime.dll"); BYTE* a = (BYTE*)(void*)GetProcAddress(m, "?RequestUIPaintFromUIThread@Presenter@ui@rex@@QEAAXXZ"); static const BYTE av[] = {0x80, 0xb9, 0xe9, 1, 0, 0, 1, 0x75, 8, 0xc6, 0x81, 0xeb, 1, 0, 0, 1, 0xc3}, ret = 0xc3;
  if (!a || memcmp(a, av, sizeof av)) Journal("jeu : affichage en double non corrige"); else Journal("jeu : une image du jeu = un envoi a l'ecran (%d)", Poser(a, &ret, 1));
  static const BYTE pv[] = {0x48, 0x8b, 1, 0x48, 0x8b, 0x40, 0x40, 0x48, 0x8b, 0xb5, 0x28, 2, 0, 0}; BYTE* p = (BYTE*)m + 0x100ad1; auto nt = (IMAGE_NT_HEADERS*)((BYTE*)m + ((IMAGE_DOS_HEADER*)m)->e_lfanew); BYTE* z;
  if (nt->OptionalHeader.SizeOfImage < 0x101000 || memcmp(p, pv, sizeof pv) || !(z = Proche((BYTE*)m))) { Journal("jeu : mesure des images indisponible"); return; }
  static const BYTE la[] = {0xba, 2, 0, 0, 0, 0xff, 0x90, 0xf8, 0, 0, 0}, trois = 3; BYTE* l = (BYTE*)m + 0xff4b5; Journal("jeu : 3 envois possibles a l'ecran (%d)", !memcmp(l, la, sizeof la) && Poser(l + 1, &trois, 1));
  *(void**)z = (void*)&Envoyer; BYTE j[7] = {0x48, 0x8b, 5}; int32_t rel = (int32_t)(z - (p + 7)); memcpy(j + 3, &rel, 4); Journal("jeu : mesure des images %s", Poser(p, j, 7) ? "prete" : "refusee");
}
// File d'attente : la carte gardait 3 images du jeu d'avance alors que l'ecran n'accepte que 2 envois en attente. Carte a fond, plus de la moitie des images calculees
// n'etaient jamais montrees (46 calculees, 14 a l'ecran avec le x2). Maintenant 2 images d'avance au plus, et 3 envois possibles.
static void (*g_attendre)(void*, uint64_t);
static void Attendre(void* cp, uint64_t v) { uint64_t n = *(uint64_t*)((BYTE*)cp + 0xb80), w = *(uint64_t*)((BYTE*)cp + 0xb90 + 8 * ((n + 1) % 3)); g_attendre(cp, w > v ? w : v); }
static void File(HMODULE m) {
  static const BYTE av[] = {0x49, 0x8b, 0x94, 0x0d, 0x90, 0x0b, 0, 0, 0x4c, 0x89, 0xe9, 0xe8, 0xad, 0x33, 0, 0, 0x4d, 0x8b, 0x85, 0x80, 0x0b, 0, 0}; BYTE* q = (BYTE*)m + 0xfb773; BYTE* z;
  if (memcmp(q, av, sizeof av) || !(z = Proche((BYTE*)m))) { Journal("jeu : file d'images inconnue"); return; }
  g_attendre = (void (*)(void*, uint64_t))((BYTE*)m + 0xfeb30); BYTE j[14] = {0xff, 0x25, 0, 0, 0, 0}; void* f = (void*)&Attendre; memcpy(j + 6, &f, 8); memcpy(z, j, 14); int32_t rel = (int32_t)(z - (q + 16)); Journal("jeu : 2 images d'avance au lieu de 3 (%d)", Poser(q + 12, (BYTE*)&rel, 4));
}

static bool Limite(int n) { g_cadence = n; static auto F = (bool (*)(Vue*, Vue*))(void*)GetProcAddress(GetModuleHandleW(L"rexruntime.dll"), "?SetFlagByName@cvar@rex@@YA_NV?$basic_string_view@DU?$char_traits@D@std@@@std@@0@Z"); char x[8]; sprintf(x, "%d", n); Vue k = {"mua_frame_rate", 14}, v = {x, strlen(x)}; return F && F(&k, &v); }
// Avec le x2, une carte saturee fait tomber l'envoi (jusqu'a 14 images par seconde, mesure sur son PC). Quand elle ne suit plus, on descend une fois pour toutes :
// au rythme juste en dessous qui convient a l'ecran (90 -> 45 a 180 Hz, 60 -> 30 a 120 Hz). Pas de remontee : chaque essai se sentait en pleine partie. Chaque nouvelle partie retente 90.
struct Secours { double lent; int fait; };
static bool Secourir(Secours& s, int lim, double dt, float fps, float gpu) {  // vrai : il faut descendre
  if (fps < lim * .92f && gpu > 88) s.lent += dt; else { s.lent -= dt * .5; if (s.lent < 0) s.lent = 0; }
  if (s.lent < 6 || s.fait > 1) return false; s.lent = 0; ++s.fait; return true;
}
static DWORD WINAPI Suivi(void*) {
  HWND w = 0; for (int i = 0; i < 1200 && !w; ++i) { Sleep(50); EnumWindows(Fenetre, (LPARAM)&w); } if (!w) return 0; Sleep(3000);
  int x2 = 0; nv::Aller(g_monExe, 0, &x2); g_im.x2 = x2; char o[16] = "auto", f[16] = "60"; if (!Opt("patch_regulier", o, 16)) strcpy(o, "auto"); if (!Reglage(FicJeu(), "mua_frame_rate", f, 16)) Reglage(L"user_data\\settings.toml", "mua_frame_rate", f, 16);
  int maxi = atoi(f); bool libre = !g_regule || !strcmp(o, "free") || x2 || (maxi && maxi < 60); Regul r; double t0 = Temps(), log = t0, vu = 0; bool pret = false; int notes = 0;
  { char a[16] = "384", b[16] = "768", e[16] = "true"; Reglage(L"user_data\\settings.toml", "texture_cache_memory_limit_soft", a, 16); Reglage(L"user_data\\settings.toml", "texture_cache_memory_limit_hard", b, 16); Reglage(L"user_data\\settings.toml", "async_shader_compilation", e, 16); Journal("jeu : memoire des textures %s a %s Mo, effets prepares a part : %s, cadence %s", a, b, e, f); }
  for (;; Sleep(250)) {
    double t = Temps(), dt = t - t0; t0 = t; if (dt > 1) dt = 1; blocage::Ecrire(); if (!IsWindow(w)) return 0;
    if (!pret || t - vu > 12) { vu = t; MONITORINFOEXW mi; mi.cbSize = sizeof mi; DEVMODEW d = {}; d.dmSize = sizeof d; if (GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi) && EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &d)) { g_im.vrr = nv::Vrr(mi.szDevice); int av = Variable(); int m = Mesurer(); if (m) { g_im.reel = m; if (m < (int)d.dmDisplayFrequency * .92f) g_im.var = 1; else if (g_im.fps < d.dmDisplayFrequency * .85f) g_im.var = 0; }
      if (!pret || g_im.hz != (int)d.dmDisplayFrequency || av != Variable()) { g_im.hz = d.dmDisplayFrequency; pret = true; Journal("jeu : ecran regle a %d Hz, mesure a %d : G-SYNC %s (pilote : %d)", g_im.hz, g_im.reel, Variable() ? "ACTIF" : "non actif", g_im.vrr); r.Debut(g_im.hz, maxi); g_im.palier = 0; if (!libre && Variable()) Limite(maxi > 0 ? maxi : g_im.hz); else if (!libre) { Limite(r.Palier()); g_im.palier = r.Palier(); Journal("jeu : ecran a %d Hz sans G-SYNC, palier %d", g_im.hz, r.Palier()); } } } }
    // Spider-Man avec le x2 : 180 images demandees + DLSS saturent la carte et l'envoi s'effondre a 14. La moitie de l'ecran suffit, le x2 fait le reste ; si meme ca ne passe pas, Secourir descend encore.
    static const bool spi = spider::vues::g_vraiEnvoi != 0; if (spi && x2 && pret && !g_x2n) { int c = maxi > 0 && maxi <= 60 ? maxi : Rythme(g_im.hz, 90); if (!c) c = 60; g_x2hz = g_im.hz; g_x2n = c; g_cadence = c; Journal("spiderman : x2, %d images (%d a l'ecran, %d Hz)", c, 2 * c, g_im.hz); }
    float g = nv::Charge(&g_im.gpu); static double lu; if (t - lu > 1) { lu = t; LirePc(); }
    g_im.possible = g > 0 ? g_im.fps * g : 0; bool la = t - g_im.q < .5;
    if (g_im.palier && la && r.Pas(t, dt, g_im.fps, g_im.possible)) { Limite(r.Palier()); g_im.palier = r.Palier(); if (++notes < 60) Journal("jeu : palier %d (%.0f images, carte %.0f %%, possible %.0f)", r.Palier(), g_im.fps, g_im.gpu, g_im.possible); }
    static Secours sec; static long vues; bool scene = !g_pont || pont::scenes != vues; vues = pont::scenes;  // les menus ne comptent pas
    if ((g_regule || spi) && x2 && g_x2n >= 60 && la && scene && Secourir(sec, g_x2n, dt, g_im.fps, g_im.gpu)) {
      int n0 = g_x2n, v = Rythme(g_x2hz, n0 - 1); if (!v) v = n0 / 2; bool ok = spi ? (spider::vues::g_tenu = true, g_cadence = v, true) : Limite(v); Journal("jeu : x2, %.0f images et carte a %.0f %% : limite %d -> %d (%d)", g_im.fps, g_im.gpu, n0, v, ok); g_x2n = v; t0 = Temps();
    }
    static double debut; if (la && !debut) debut = t; if (debut && t - debut > 25 && !g_im.sur) { g_im.sur = 1; OptMettre("patch_essai", "0"); }
    if (la && t - log > 30 && notes < 200) { log = t; ++notes; Journal("jeu : %.0f images, 1%% bas %.0f, regularite %.0f %%, carte %.0f %%, ecran %d Hz, processeur %.0f %%, ram %.1f/%.0f, vram %.1f/%.0f", g_im.fps, g_im.bas1, g_im.regul, g_im.gpu, g_im.hz, g_pc.cpu, g_pc.ram, g_pc.ramT, g_pc.vram, g_pc.vramT); if (g_pont) Journal("jeu : moteur rapide + DLSS / FSR 3.1 : %ld scenes transmises, %ld ratees, %ld copies epargnees", pont::scenes, pont::rates, pont::epargnees); }
  }
}
// --- dessin : remplace le petit texte « 60 FPS  16.7 ms » en haut a droite (F2)
static void Compteur(DL* d, float L, float H) {
  float e = H / 1080 * 1.05f, w = 236 * e, x = L - w - 22 * e, y = 20 * e; ImFont *gr = g_titre ? g_titre : g_gras, *pe = g_gras, *co = g_corps; if (!gr || !pe || !co) return; if (e < .7f) e = .7f, w = 236 * e, x = L - w - 22 * e, y = 20 * e; float h = 216 * e;
  float f = g_im.fps, reg = g_im.regul; int hz = g_im.hz; bool vrr = Variable(); static const ImVec4 vert(.36f, .88f, .42f, 1), or_(1, .78f, .16f, 1), rouge(1, .27f, .24f, 1); int note = f < 40 ? 3 : reg < 70 ? 2 : f < 55 || reg < 90 ? 1 : 0; const ImVec4& cr = !note ? vert : note == 1 ? or_ : rouge;
  auto Bloc = [&](ImVec2 a, ImVec2 b, V4 fo, V4 bo, float k, float ep, float om) { ImVec2 p[4]; Biais(d, p, a, b, k); if (om > 0) { ImVec2 q[4]; for (int i = 0; i < 4; ++i) q[i] = {p[i].x + om, p[i].y + om}; fConvexe(d, q, 4, C(kNoir, .6f)); } fConvexe(d, p, 4, C(fo)); if (ep > 0) fLignes(d, p, 4, C(bo), ImDrawFlags_Closed, ep); };
  Bloc({x, y}, {x + w, y + h}, {.05f, .04f, .075f, .86f}, kIvoire, 9 * e, 2 * e, 4 * e);
  char s[64]; sprintf(s, "%.0f", f); float t = 58 * e; ImVec2 m = Mesure(gr, t, s); float bx = x + 20 * e, by = y + 4 * e; Ecrit(d, gr, t, {bx + 2.5f * e, by + 2.5f * e}, C(kNoir), s); Ecrit(d, gr, t, {bx, by}, C(kIvoire), s); Ecrit(d, pe, 20 * e, {bx + m.x + 7 * e, by + 30 * e}, C(kJaune), "FPS");
  S v = !note ? (g_fr ? "FLUIDE" : "SMOOTH") : note == 1 ? (g_fr ? "MOYEN" : "FAIR") : note == 2 ? (g_fr ? "SACCADE" : "JERKY") : (g_fr ? "TROP LENT" : "TOO SLOW"); float tv = 17 * e; m = Mesure(pe, tv, v); float px = x + w - m.x - 34 * e, py = y + 13 * e; Bloc({px, py}, {x + w - 12 * e, py + 26 * e}, cr, kNoir, 5 * e, 1.5f * e, 2 * e); Ecrit(d, pe, tv, {px + 11 * e, py + 13 * e - m.y * .5f + 1 * e}, C(kNoir), v);
  float ty = 14.5f * e; ImU32 gc = C({.80f, .78f, .86f, 1}); sprintf(s, g_fr ? "1 %% bas  %.0f" : "1%% low  %.0f", g_im.bas1); m = Mesure(co, ty, s); Ecrit(d, co, ty, {x + w - 13 * e - m.x, y + 45 * e}, gc, s);
  // courbe : une barre par image, plus haute = image restee plus longtemps
  float gx = x + 14 * e, gy = y + 72 * e, gw = w - 28 * e, gh = 36 * e; int nb = 80; long n = g_im.n; float pas = gw / nb, ech = g_im.ms > 0 ? gh * .5f / g_im.ms : 1; oRectF(d, {gx, gy}, {gx + gw, gy + gh}, C(kNoir, .55f), 0, 0);
  for (int i = 0; i < nb && i < n; ++i) { float ms = (float)(1000 * g_im.ecart[(n - 1 - i) & 511]), hb = ms * ech; if (hb > gh) hb = gh; float ec = g_im.ms > 0 ? ms / g_im.ms : 1; ImU32 k = C(ec < 1.25f ? vert : ec < 1.8f ? or_ : rouge); float x1 = gx + gw - i * pas; oRectF(d, {x1 - pas + 1, gy + gh - hb}, {x1, gy + gh}, k, 0, 0); }
  oLigne(d, {gx, gy + gh * .5f}, {gx + gw, gy + gh * .5f}, C(kIvoire, .35f), 1);
  if (g_im.x2) sprintf(s, "x2 : %.0f   %d Hz%s", f * 2, hz, vrr ? "  G-SYNC" : ""); else if (g_im.palier) sprintf(s, g_fr ? "Palier %d   %d Hz" : "Step %d   %d Hz", g_im.palier, hz); else sprintf(s, "%d Hz%s", hz, vrr ? "  G-SYNC" : ""); Ecrit(d, co, ty, {gx, y + 114 * e}, C(kIvoire), s);
  sprintf(s, "%.1f ms", g_im.ms); m = Mesure(co, ty, s); Ecrit(d, co, ty, {x + w - 13 * e - m.x, y + 114 * e}, gc, s);
  // processeur, carte graphique, memoires : nom, jauge, valeur
  struct { S n; float v; int go; float o, t; } li[4] = {{"CPU", g_pc.cpu, 0, 0, 0}, {"GPU", g_im.gpu, 0, 0, 0}, {"RAM", g_pc.ramT > 0 ? 100 * g_pc.ram / g_pc.ramT : 0, 1, g_pc.ram, g_pc.ramT}, {"VRAM", g_pc.vramT > 0 ? 100 * g_pc.vram / g_pc.vramT : 0, 1, g_pc.vram, g_pc.vramT}};
  for (int i = 0; i < 4; ++i) {
    float yl = y + (136 + 19 * i) * e, ja = gx + 42 * e, jb = x + w - 100 * e, cy = yl + ty * .56f; if (li[i].v <= 0) snprintf(s, sizeof s, "-"); else if (li[i].go) { snprintf(s, sizeof s, g_fr ? "%.1f / %.0f Go" : "%.1f / %.0f GB", li[i].o, li[i].t); if (g_fr) for (char* p = s; *p; ++p) if (*p == '.') { *p = ','; break; } } else snprintf(s, sizeof s, "%.0f %%", li[i].v);
    Ecrit(d, pe, ty, {gx, yl}, C(kJaune), li[i].n); m = Mesure(co, ty, s); Ecrit(d, co, ty, {x + w - 13 * e - m.x, yl}, C(kIvoire), s);
    float p = li[i].v / 100; if (p > 1) p = 1; oRectF(d, {ja, cy - 3.5f * e}, {jb, cy + 3.5f * e}, C({1, 1, 1, 1}, .14f), 0, 0); if (p > 0) oRectF(d, {ja, cy - 3.5f * e}, {ja + (jb - ja) * p, cy + 3.5f * e}, C(p < .75f ? vert : p < .92f ? or_ : rouge), 0, 0);
  }
}
// F9 : montre ou cache le compteur en jeu (F2 marche toujours). Il part du choix fait dans le lanceur. Dessine ici, par-dessus le jeu ; celui d'origine n'est plus trace.
static bool g_montre; static void Montrer(DL* d, float L, float H) {
  static bool lu, av; if (!lu) { lu = true; GetAsyncKeyState(VK_F9); GetAsyncKeyState(VK_F2); char v[16] = "true"; if (!Reglage(FicJeu(), "mua_show_frame_counter", v, 16)) Reglage(L"user_data\\settings.toml", "mua_show_frame_counter", v, 16); g_montre = strcmp(v, "false"); }
  DWORD p = 0; GetWindowThreadProcessId(GetForegroundWindow(), &p); bool la = p == GetCurrentProcessId() && ((GetAsyncKeyState(VK_F9) | GetAsyncKeyState(VK_F2)) & 0x8001); if (la && !av) { g_montre = !g_montre; Journal("jeu : compteur %s", g_montre ? "affiche" : "cache"); } av = la;
  if (g_montre && d) { float e = g_e; PreparerPoint(d); Compteur(d, L, H); g_e = e; }
}
