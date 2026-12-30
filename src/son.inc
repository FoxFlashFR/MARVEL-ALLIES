// ---------------------------------------------------------------- musique du lanceur
#include <commdlg.h>
extern "C" { void Son_Volume(float); float Son_Niveau(void); long long Son_Position(long long*); int Son_Charger(const wchar_t*, int); int Son_Ouvrir(void); void Son_Effet(const float*, int, float, float, float); }
static struct { int actif = 1, volume = 35, perso = 0, fx = 2; bool lu = false; } g_son;
static volatile LONG g_sonCharge, g_sonErr, g_sonImage, g_sonChoix; static volatile DWORD g_sonVu, g_sonJeu; static HWND g_sonFen; static wchar_t g_sonNom[128];
static void SonDossier(wchar_t* p, const wchar_t* f) { CheminPatch(p, L"musique\\"); wcscat(p, f); }
static const wchar_t* const kExt[] = {L"mp3", L"ogg", L"flac", L"wav"};
static bool SonPerso(wchar_t* p) { for (auto e : kExt) { wchar_t n[40]; swprintf(n, 40, L"ma_musique.%ls", e); SonDossier(p, n); if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) return true; } return false; }
static void SonIni(wchar_t* p) { SonDossier(p, L"musique.ini"); }
static void SonGarder() {
  wchar_t p[MAX_PATH + 80], v[16]; SonIni(p); if (GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) { HANDLE h = CreateFileW(p, GENERIC_WRITE, 0, 0, CREATE_NEW, 0, 0); if (h != INVALID_HANDLE_VALUE) { DWORD n; WriteFile(h, "\xff\xfe", 2, &n, 0); CloseHandle(h); } }
  const struct { const wchar_t* c; int v; } t[] = {{L"actif", g_son.actif}, {L"volume", g_son.volume}, {L"perso", g_son.perso}, {L"bruitages", g_son.fx}}; for (auto& x : t) { swprintf(v, 16, L"%d", x.v); WritePrivateProfileStringW(L"musique", x.c, v, p); } WritePrivateProfileStringW(L"musique", L"titre", g_sonNom, p);
}
static DWORD WINAPI SonCharger(void*) {
  Son_Ouvrir(); wchar_t p[MAX_PATH + 80]; int r = 1; bool perso = g_son.perso && SonPerso(p); if (perso) r = Son_Charger(p, 0); if (perso && r == 1) { g_sonErr = 1; } if (!perso || r == 1) { SonDossier(p, L"theme.ogg"); r = Son_Charger(p, 1); if (r) g_sonErr = r + 1; }
  Journal("musique : %s, code %d", perso ? "la tienne" : "theme", r); InterlockedExchange(&g_sonCharge, 0); return 0;
}
// Un bruitage : jamais deux survols colles, et pas de survol juste apres un clic (la page change sous la souris).
static void Fx(int q, float ou) {
  static bool pret; static DWORD der, derFort; static unsigned al = 1; DWORD t = GetTickCount(); if (!g_son.lu || g_son.fx <= 0) return;
  if (q == fxSurvol ? t - der < 35 || t - derFort < 130 : q == fxCurseur ? t - der < 45 : t - derFort < 40) return; der = t; if (q != fxSurvol && q != fxCurseur) derFort = t;
  if (!pret) { pret = true; FabriquerFx(); }
  static const float niv[fxNb] = {.075f, .20f, .19f, .21f, .30f, .07f, .19f, .55f}, fort[] = {0, .45f, 1, 1.8f}; al = al * 1103515245u + 12345; float h = 1 + ((int)(al >> 16 & 255) - 128) / 128.f * (q == fxJouer || q == fxSauver ? 0 : .055f);
  Son_Effet(g_fx[q].data(), (int)g_fx[q].size(), niv[q] * fort[g_son.fx], ou * .6f, h); if (g_noter) Journal("bruitage %d a %.2f", q, ou);
}
static void SonLancer() { if (InterlockedExchange(&g_sonCharge, 1)) return; g_sonErr = 0; if (HANDLE t = CreateThread(0, 0, SonCharger, 0, 0, 0)) CloseHandle(t); else g_sonCharge = 0; }
static DWORD WINAPI SonChoisir(void*) {
  wchar_t f[1024] = {}, d[MAX_PATH + 80], n[40]; OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = g_sonFen; o.lpstrFile = f; o.nMaxFile = 1024; o.lpstrTitle = g_fr ? L"Choisis ta musique" : L"Choose your music";
  o.lpstrFilter = L"Musique / Music (mp3, ogg, flac, wav)\0*.mp3;*.ogg;*.flac;*.wav\0"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_HIDEREADONLY;
  auto Ouvrir = (BOOL(WINAPI*)(OPENFILENAMEW*))(void*)GetProcAddress(LoadLibraryW(L"comdlg32.dll"), "GetOpenFileNameW");
  if (Ouvrir && Ouvrir(&o)) {
    const wchar_t* e = wcsrchr(f, L'.'); bool ok = false; if (e) for (auto x : kExt) if (!_wcsicmp(e + 1, x)) {
      wchar_t t[MAX_PATH + 80]; swprintf(n, 40, L"ma_musique.%ls", x); SonDossier(d, n); SonDossier(t, L"copie.tmp");
      if (CopyFileW(f, t, FALSE)) { SetFileAttributesW(t, FILE_ATTRIBUTE_NORMAL); wchar_t v[MAX_PATH + 80]; while (SonPerso(v) && DeleteFileW(v)) {} ok = MoveFileExW(t, d, MOVEFILE_REPLACE_EXISTING); }
    }
    if (ok) { const wchar_t* b = wcsrchr(f, L'\\'); b = b ? b + 1 : f; wcsncpy(g_sonNom, b, 127); if (wchar_t* q = wcsrchr(g_sonNom, L'.')) *q = 0; g_son.perso = g_son.actif = 1; SonGarder(); while (g_sonCharge) Sleep(20); SonLancer(); }
    else g_sonErr = 4;
    Journal("musique choisie : %d", ok);
  }
  InterlockedExchange(&g_sonChoix, 0); return 0;
}
static DWORD WINAPI SonVeille(void*) {  // coupe tout seul quand le lanceur ne se dessine plus (jeu lance, fenetre reduite)
  for (;;) { Sleep(60); DWORD t = GetTickCount(); bool la = t - g_sonVu < 900 && (!g_sonJeu || t - g_sonJeu > 2500); float v = g_son.volume / 100.f; Son_Volume(la && g_son.actif ? v * v * 1.6f : 0); }
}
static void SonImage() {  // une fois par image du lanceur
  g_sonVu = GetTickCount(); if (g_son.lu) return; g_son.lu = true; g_sonFen = GetActiveWindow(); wchar_t p[MAX_PATH + 80]; SonIni(p);
  g_son.actif = GetPrivateProfileIntW(L"musique", L"actif", 1, p) != 0; g_son.volume = GetPrivateProfileIntW(L"musique", L"volume", 35, p); if (g_son.volume < 0 || g_son.volume > 100) g_son.volume = 35; g_son.perso = GetPrivateProfileIntW(L"musique", L"perso", 1, p) != 0; GetPrivateProfileStringW(L"musique", L"titre", L"", g_sonNom, 128, p); g_son.fx = GetPrivateProfileIntW(L"musique", L"bruitages", 2, p); if (g_son.fx < 0 || g_son.fx > 3) g_son.fx = 2;
  SonLancer(); if (HANDLE t = CreateThread(0, 0, SonVeille, 0, 0, 0)) CloseHandle(t);
}
static void SonJeuLance() { if (!g_sonJeu || GetTickCount() - g_sonJeu > 1500) Fx(fxJouer, .3f); g_sonJeu = GetTickCount() | 1; }

// lignes de reglage, page Jeu
static void SonLignes(void* ui) {
  static const char* const n[] = {"Off", "Original theme", "My music"}; wchar_t p[MAX_PATH + 80]; bool a = SonPerso(p);
  Ligne(ui, "Launcher music", g_sonErr == 2 ? "The music file is missing: run the installer again." : g_sonErr == 3 ? "No sound output was found on this PC." : "Plays in a loop in this launcher and stops when the game starts. The speaker at the bottom mutes it.");
  int k = Choisir(ui, "patch_son", n, 3, !g_son.actif ? 0 : g_son.perso && a ? 2 : 1);
  if (k == 0) { g_son.actif = 0; SonGarder(); } else if (k == 1) { bool ch = g_son.perso; g_son.actif = 1; g_son.perso = 0; SonGarder(); if (ch) SonLancer(); }
  else if (k == 2) { if (a) { bool ch = !g_son.perso; g_son.actif = g_son.perso = 1; SonGarder(); if (ch) SonLancer(); } else k = 9; }
  static char aide[420]; char nom[300] = {}; if (a) WideCharToMultiByte(CP_UTF8, 0, g_sonNom, -1, nom, 299, 0, 0);
  if (g_sonErr == 1 || g_sonErr == 4) strcpy(aide, Tr("This file can't be read. Take an MP3, OGG, FLAC or WAV file.")); else if (a) snprintf(aide, sizeof aide, Tr("Chosen: %s"), nom[0] ? nom : "ma_musique"); else strcpy(aide, Tr("Choose an MP3 on your PC. The launcher keeps its own copy."));
  Ligne(ui, "My music", aide); static const ImVec2 large(-FLT_MIN, 0); if ((hButton("Choose a file...", large) || k == 9) && !InterlockedExchange(&g_sonChoix, 1)) { g_sonFen = GetActiveWindow(); if (HANDLE t = CreateThread(0, 0, SonChoisir, 0, 0, 0)) CloseHandle(t); else g_sonChoix = 0; }
  Ligne(ui, "Music volume", 0); int v = g_son.volume; if (hSliderI("##patch_vol", &v, 0, 100, "%d %%", ImGuiSliderFlags_AlwaysClamp)) { g_son.volume = v; if (v) g_son.actif = 1; } static bool tient; bool t = fActif(); if (tient && !t) SonGarder(); tient = t;
  static const char* const b[] = {"Off", "Soft", "Regular", "Loud"}; Ligne(ui, "Interface sounds", "Small comics sounds when you move between buttons, click and start the game. Separate from the music.");
  k = Choisir(ui, "patch_fx", b, 4, g_son.fx); if (k >= 0) { g_son.fx = k; SonGarder(); Fx(fxValider); }
}
// haut-parleur et petit curseur, en bas sur toutes les pages
static void SonBas(ImVec2 quitter, float fin) {
  if (!fPlacer || !fSouris) return; float s = g_e, h = 48 * s, x = quitter.x - 62 * s, y = quitter.y; if (x < fin + 14 * s) return; DL* d = fListe(); float al = fStyle().Alpha;
  fPlacer({x, y}); bool cl = oInvis("##patch_son_coupe", {50 * s, h}, ImGuiButtonFlags_EnableNav); if (cl) { g_son.actif = !g_son.actif; if (g_son.actif && !g_son.volume) g_son.volume = 35; SonGarder(); Fx(g_son.actif ? fxValider : fxRetour, .4f); } Noter();
  ImVec2 a, b; fMin(&a); fMax(&b); bool su = fSurvol(0); Anim& n = Animer(fId(), su, g_son.actif, fActif()); bool fo = FocusNav(); Pave(d, a, b, h * .20f, Mel(kBouton, kBoutonS, n.s), Mel({.40f, .36f, .48f, 1}, kIvoire, n.s), 2.5f * s, 4.5f * s, al, 0); if (fo) Cadre(d, a, b, h * .22f);
  ImVec2 c((a.x + b.x) * .5f - 6 * s, (a.y + b.y) * .5f); ImU32 k = C(g_son.actif ? kIvoire : ImVec4(.55f, .52f, .62f, 1), al); oRectF(d, {c.x - 9 * s, c.y - 4 * s}, {c.x - 3 * s, c.y + 4 * s}, k, 0, 0); ImVec2 q[4] = {{c.x - 4 * s, c.y - 4 * s}, {c.x + 3 * s, c.y - 10 * s}, {c.x + 3 * s, c.y + 10 * s}, {c.x - 4 * s, c.y + 4 * s}}; fConvexe(d, q, 4, k);
  if (g_son.actif) for (int i = 0; i < 1 + (g_son.volume > 45); ++i) { ImVec2 o[7]; float r = (6 + 5.5f * i + (float)sin(g_t * 5) * .7f) * s; for (int j = 0; j < 7; ++j) { float g = -.8f + j * .2667f; o[j] = {c.x + 5 * s + cosf(g) * r - 2 * s, c.y + sinf(g) * r}; } fLignes(d, o, 7, C(g_acc.x > .6f ? g_chaud : kIvoire, al), 0, 2.4f * s); }
  else { oLigne(d, {c.x + 7 * s, c.y - 5 * s}, {c.x + 17 * s, c.y + 5 * s}, C(g_chaud, al), 2.6f * s); oLigne(d, {c.x + 17 * s, c.y - 5 * s}, {c.x + 7 * s, c.y + 5 * s}, C(g_chaud, al), 2.6f * s); }
  float l = 116 * s, x2 = x - l - 14 * s; if (x2 < fin + 14 * s) return;
  fPlacer({x2, y + 8 * s}); static bool tire; oInvis("##patch_son_volume", {l, h - 16 * s}, 1 << 0); bool act = fActif(); fMin(&a); fMax(&b); if (act) { ImVec2 m; fSouris(&m); if (m.x > -1e6f) { float v = (m.x - a.x) / l; g_son.volume = (int)((v < 0 ? 0 : v > 1 ? 1 : v) * 100 + .5f); g_son.actif = g_son.volume > 0; } } if (tire && !act) SonGarder(); tire = act;
  Anim& n2 = Animer(fId(), fSurvol(0) || act, true, act); float v = g_son.actif ? g_son.volume / 100.f : 0, cy = (a.y + b.y) * .5f, e = (3.2f + 1.4f * n2.s) * s; Pave(d, {a.x, cy - e}, {b.x, cy + e}, 3 * s, kBoutonS, {.45f, .41f, .54f, 1}, 1.2f * s, 0, al, 0); if (v > .01f) Pave(d, {a.x, cy - e}, {a.x + 5 * s + (l - 5 * s) * v, cy + e}, 3 * s, g_acc, g_acc, 0, 0, al, 0);
  float px = a.x + 4 * s + (l - 8 * s) * v, pr = (7 + 2 * n2.s) * s; Pave(d, {px - pr * .7f, cy - pr}, {px + pr * .7f, cy + pr}, 3 * s, kIvoire, kNoir, 2 * s, 2 * s, al, 0);
}
