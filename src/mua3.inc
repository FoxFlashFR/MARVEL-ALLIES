// ---------------------------------------------------------------- onglet Marvel Ultimate Alliance 3 : un simple raccourci
// Ce jeu a son propre portage PC (MUA3 Native, par KaikoClanworth1), installe a part par la joueuse avec sa copie du jeu. Ici on ne fait que trouver son mua3.exe et le lancer :
// aucun fichier de ce jeu n'est lu, copie ni telecharge.
#include "../mua3-ultrawide/succes3.h"
#include <algorithm>
static int Fg3(int mode, int* etat);
namespace mua3 {
static volatile int g_x2, g_x2Err = 1;  // generation d'images de NVIDIA : etat lu dans le pilote ; erreur 1 : pas encore lu
typedef std::wstring W; static CRITICAL_SECTION g_cs; static W g_exe; static volatile int g_etat; static volatile LONG g_travail; static volatile bool g_joue, g_rate;  // etat : 0 pas cherche, 1 cherche, 2 trouve, 3 absent
static bool Bon(const W& f) { size_t i = f.rfind(L'\\'); WIN32_FILE_ATTRIBUTE_DATA a; return i != f.npos && !_wcsicmp(f.c_str() + i + 1, L"mua3.exe") && GetFileAttributesExW(f.c_str(), GetFileExInfoStandard, &a) && !(a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && (a.nFileSizeHigh || a.nFileSizeLow > 20u << 20); }
static void Garder(const W& f) { EnterCriticalSection(&g_cs); g_exe = f; LeaveCriticalSection(&g_cs); }
static W Exe() { EnterCriticalSection(&g_cs); W f = g_exe; LeaveCriticalSection(&g_cs); return f; }
static bool Dossier(W d, W& f) { while (!d.empty() && (d.back() == L'\\' || d.back() == L'"')) d.pop_back(); if (!d.empty() && d[0] == L'"') d.erase(0, 1); if (d.empty()) return false; f = d + L"\\mua3.exe"; return Bon(f); }
static bool Registre(HKEY r, W& f) {  // ce que son installateur a note dans « Applications installees »
  HKEY k; const wchar_t* c = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall"; if (RegOpenKeyExW(r, c, 0, KEY_READ | KEY_WOW64_64KEY, &k)) return false; bool ok = false; wchar_t n[260];
  for (DWORD i = 0; !ok; ++i) { DWORD l = 260; if (RegEnumKeyExW(k, i, n, &l, 0, 0, 0, 0)) break; wchar_t v[1024] = {}; DWORD t = sizeof v; if (RegGetValueW(k, n, L"DisplayName", RRF_RT_REG_SZ, 0, v, &t) || (!wcsstr(v, L"MUA3") && !wcsstr(v, L"Ultimate Alliance 3"))) continue; t = sizeof v; if (!RegGetValueW(k, n, L"InstallLocation", RRF_RT_REG_SZ, 0, v, &t)) ok = Dossier(v, f); }
  RegCloseKey(k); return ok;
}
static bool Trouver(W& f) {
  wchar_t p[MAX_PATH + 40], b[1100] = {}; CheminPatch(p, L"mua3.txt"); if (FILE* h = _wfopen(p, L"rb")) { size_t n = fread(b, 2, 1099, h); b[n] = 0; fclose(h); if (Bon(f = b)) return true; }
  if (Registre(HKEY_CURRENT_USER, f) || Registre(HKEY_LOCAL_MACHINE, f)) return true;
  static const wchar_t* const nom[] = {L"mua3-native", L"MUA3 Native", L"MUA3Native"}; static const wchar_t* const ou[] = {L"Recomp Library\\", L"RecompLauncher\\", L"Games\\", L"Jeux\\", L""};
  { wchar_t m[MAX_PATH]; GetModuleFileNameW(g_moi, m, MAX_PATH); for (int i = 0; i < 2; ++i) if (wchar_t* q = wcsrchr(m, L'\\')) *q = 0; for (auto x : nom) if (Dossier(W(m) + L"\\" + x, f)) return true; }
  for (wchar_t c = L'C'; c <= L'Z'; ++c) { wchar_t r[4] = {c, L':', L'\\', 0}; if (GetDriveTypeW(r) != DRIVE_FIXED) continue; for (auto o : ou) for (auto x : nom) if (Dossier(W(r) + o + x, f)) return true; }
  return false;
}
static DWORD WINAPI Chercher(void*) { UINT e = SetErrorMode(SEM_FAILCRITICALERRORS); W f; bool ok = Trouver(f); SetErrorMode(e); Garder(ok ? f : L""); g_etat = ok ? 2 : 3; { int x = 0, r = Fg3(0, &x); g_x2 = x; g_x2Err = r;
#ifdef BANC
    g_x2Err = 0;
#endif
  } Journal("mua3 : portage %s", ok ? "trouve" : "absent"); return 0; }
static BOOL CALLBACK Fen(HWND h, LPARAM l) { DWORD p; GetWindowThreadProcessId(h, &p); RECT r; if (p != GetCurrentProcessId() || !IsWindowVisible(h) || GetWindow(h, GW_OWNER) || !GetClientRect(h, &r) || r.right < 600) return TRUE; *(HWND*)l = h; return FALSE; }
static DWORD WINAPI Choisir(void*) {
  wchar_t f[1024] = {}; HWND w = 0; EnumWindows(Fen, (LPARAM)&w); OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = w; o.lpstrFile = f; o.nMaxFile = 1024; o.lpstrTitle = g_fr ? L"Marvel Ultimate Alliance 3 : choisis mua3.exe" : L"Marvel Ultimate Alliance 3: choose mua3.exe"; o.lpstrFilter = L"mua3.exe\0mua3.exe\0"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_HIDEREADONLY;
  auto Ouvrir = (BOOL(WINAPI*)(OPENFILENAMEW*))(void*)GetProcAddress(LoadLibraryW(L"comdlg32.dll"), "GetOpenFileNameW");
  if (Ouvrir && Ouvrir(&o)) { if (Bon(f)) { Garder(f); g_etat = 2; g_rate = false; wchar_t p[MAX_PATH + 40]; CheminPatch(p, L"mua3.txt"); if (FILE* h = _wfopen(p, L"wb")) { fwrite(f, 2, wcslen(f), h); fclose(h); } Journal("mua3 : portage choisi a la main"); } else MessageBoxW(w, g_fr ? L"Ce n'est pas le bon fichier. Il faut mua3.exe, dans le dossier o\u00f9 tu as install\u00e9 MUA3 Native." : L"This is not the right file. Choose mua3.exe, in the folder where you installed MUA3 Native.", L"MARVEL ALLIES", MB_ICONWARNING); }
  InterlockedExchange(&g_travail, 0); return 0;
}
// Ultrawide : un petit version.dll a nous, pose a cote de mua3.exe au moment de jouer, enleve des qu'on dit non. Celui d'un autre n'est jamais touche.
static bool Large() { DEVMODEW m = {}; m.dmSize = sizeof m; return EnumDisplaySettingsW(0, ENUM_CURRENT_SETTINGS, &m) && m.dmPelsHeight && m.dmPelsWidth * 9 > m.dmPelsHeight * 16 + m.dmPelsHeight / 4; }
static bool Oui(const char* c) { char v[8]; return !Opt(c, v, 8) || strcmp(v, "non"); }
static bool Voulu() { return Oui("mua3_large"); }
static void Poser21(const W& d) {
  W f = d + L"\\version.dll"; std::string s; bool la = GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES; if (la && (!parties::Lire(f, s) || s.find("MUA3 ultrawide FoxFlashFR") == s.npos)) { Journal("mua3 : un autre version.dll est deja la, ultrawide laisse de cote"); return; }
  bool lg = Voulu() && Large(), cp = Oui("mua3_compteur"); { W i = d + L"\\marvel-allies.ini"; if (lg || cp || la) { auto E = [&](const wchar_t* c, bool v) { WritePrivateProfileStringW(L"mua3", c, v ? L"1" : L"0", i.c_str()); }; E(L"large", lg); E(L"compteur", cp); E(L"bords", Oui("mua3_bords")); E(L"francais", g_fr); E(L"x2", g_x2 != 0); } }
  if (!lg && !cp) { if (la) Journal("mua3 : ultrawide enleve (%d)", DeleteFileW(f.c_str())); return; }
  HRSRC h = FindResourceW(g_mod, L"MUA3UW", (LPCWSTR)RT_RCDATA); const char* p = h ? (const char*)LockResource(LoadResource(g_mod, h)) : 0; DWORD n = h ? SizeofResource(g_mod, h) : 0; if (!p) return; if (la && s.size() == n && !memcmp(s.data(), p, n)) return; Journal("mua3 : ultrawide pose (%d)", parties::Ecrire(f, p, n));
}
// Deux reglages du portage, dans son mua3.ini, juste avant de jouer ; l'ancienne valeur est gardee et remise des qu'on dit non.
// FPS stables : a 240 images demandees la carte est a fond et le rythme change sans arret ; 120 lui laisse de la marge. Un reglage deja plus bas n'est jamais monte. Compteur : le sien est cache quand le notre est la.
static void Regler(const W& d) {
  W f = d + L"\\mua3.ini"; if (GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES) return; char v[16];
  auto Un = [&](const wchar_t* cle, const char* garde, bool oui, int voulu, bool plafond) {
    int n = GetPrivateProfileIntW(L"video", cle, -1, f.c_str()); if (n < 0) return; wchar_t b[16]; if (oui) { if (plafond ? n <= voulu : n == voulu) return; sprintf(v, "%d", n); OptMettre(garde, v); swprintf(b, 16, L"%d", voulu); }
    else { if (n != voulu || !Opt(garde, v, 16) || !strcmp(v, "-")) return; swprintf(b, 16, L"%hs", v); OptMettre(garde, "-"); } bool ok = WritePrivateProfileStringW(L"video", cle, b, f.c_str()); Journal("mua3 : %ls = %ls (%d)", cle, b, ok);
  };
  { int n = GetPrivateProfileIntW(L"video", L"fps_target", -1, f.c_str()), base = n; bool garde = Opt("mua3_avant_fps", v, 16) && strcmp(v, "-"); if (garde && n == GetPrivateProfileIntW(L"mua3", L"fps_pose", 120, (d + L"\\marvel-allies.ini").c_str())) base = atoi(v);  // la valeur choisie par la joueuse
    DEVMODEW e = {}; e.dmSize = sizeof e; int hz = EnumDisplaySettingsW(0, ENUM_CURRENT_SETTINGS, &e) && e.dmDisplayFrequency >= 100 ? (int)e.dmDisplayFrequency : 120, cap = g_x2 ? hz / 2 : Oui("mua3_stable") ? 120 : 0, but = cap && (base > cap || !base) ? cap : base;  // generation : la moitie de l'ecran, le pilote fait l'autre moitie
    if (n >= 0) { if (but != base) { sprintf(v, "%d", base); OptMettre("mua3_avant_fps", v); wchar_t p[16]; swprintf(p, 16, L"%d", but); WritePrivateProfileStringW(L"mua3", L"fps_pose", p, (d + L"\\marvel-allies.ini").c_str()); } else if (garde) OptMettre("mua3_avant_fps", "-"); if (but != n) { wchar_t p[16]; swprintf(p, 16, L"%d", but); Journal("mua3 : fps_target = %d (%d)", but, WritePrivateProfileStringW(L"video", L"fps_target", p, f.c_str())); } } }
  Un(L"show_fps", "mua3_avant_compteur", Oui("mua3_compteur"), 0, false);
  Un(L"vsync", "mua3_avant_vsync", g_x2, 0, false);  // en Vulkan, chaque morceau charge attend la fin de l'affichage : avec la synchro et les images x2, 11 ms a chaque fois, soit une minute de chargement
  Un(L"renderer", "mua3_avant_moteur", g_x2, 1, false);  // en Direct3D 11, la generation d'images bloque ce portage a chaque fois (dans le pilote) : elle ne tourne qu'avec son moteur Vulkan
}
static bool Temoin(const W& d) {
  if (g_x2 && GetFileAttributesW((d + L"\\vulkan_starting.txt").c_str()) != INVALID_FILE_ATTRIBUTES) return true;  // pose par le portage au demarrage de Vulkan, enleve quand tout va bien : sinon il reviendrait a Direct3D 11
  HRSRC h = FindResourceW(g_mod, L"MUA3UW", (LPCWSTR)RT_RCDATA); const char* p = h ? (const char*)LockResource(LoadResource(g_mod, h)) : 0; if (!p) return false;
  for (auto n : {L"\\ultrawide-essai.txt", L"\\ultrawide-perdu.txt"}) { std::string s; if (parties::Lire(d + n, s) && s.size() > 10 && std::string(p, SizeofResource(g_mod, h)).find(s) != std::string::npos) return true; } return false;
}
static void Oublier(const W& d) { DeleteFileW((d + L"\\ultrawide-essai.txt").c_str()); DeleteFileW((d + L"\\ultrawide-perdu.txt").c_str()); }
static void ApresPanne(const W& d) {  // le jeu s'est bloque, a plante ou a perdu la carte graphique : on coupe d'abord la generation d'images ; si ca recommence sans elle, le module remet l'interface au milieu
  if (!g_x2 || !Temoin(d)) return; int x = 0, r = Fg3(2, &x); g_x2 = x; g_x2Err = r; if (x) return; OptMettre("mua3_x2_coupe", "oui"); Oublier(d); DeleteFileW((d + L"\\vulkan_starting.txt").c_str()); Journal("mua3 : generation coupee apres une panne");
}
static DWORD WINAPI Jouer(void*) {  // le lanceur se range, se tait, et revient quand le jeu se ferme
  W f = Exe(), d = f.substr(0, f.rfind(L'\\')), c = L"\"" + f + L"\""; std::vector<wchar_t> l(c.begin(), c.end()); l.push_back(0); STARTUPINFOW si = {}; si.cb = sizeof si; PROCESS_INFORMATION pi = {};
  if (Bon(f)) ApresPanne(d), Poser21(d), Regler(d);
  if (!Bon(f) || !CreateProcessW(f.c_str(), l.data(), 0, 0, FALSE, 0, 0, d.c_str(), &si, &pi)) { Journal("mua3 : lancement refuse (%lu)", GetLastError()); g_rate = true; if (!Bon(f)) g_etat = 3; InterlockedExchange(&g_travail, 0); return 0; }
  g_joue = g_autreJeu = true; AllowSetForegroundWindow(pi.dwProcessId); CloseHandle(pi.hThread); Journal("mua3 : jeu lance"); HWND w = 0; EnumWindows(Fen, (LPARAM)&w); bool range = false; DWORD t0 = GetTickCount();
  while (WaitForSingleObject(pi.hProcess, 250) == WAIT_TIMEOUT) { g_sonJeu = GetTickCount(); if (!range && GetTickCount() - t0 > 1500) { range = true; if (w) ShowWindowAsync(w, SW_MINIMIZE); } }
  DWORD code = 0; GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hProcess); Journal("mua3 : jeu ferme (%lu)", code); if (!code) DeleteFileW((d + L"\\ultrawide-essai.txt").c_str()); g_rate = code && (GetTickCount() - t0 < 6000 || code >= 0xC0000000); if (range && w) { ShowWindowAsync(w, SW_RESTORE); SetForegroundWindow(w); } g_sonJeu = 0; g_joue = g_autreJeu = false; InterlockedExchange(&g_travail, 0); return 0;
}
static void Faire(LPTHREAD_START_ROUTINE f) { if (InterlockedExchange(&g_travail, 1)) return; if (HANDLE h = CreateThread(0, 0, f, 0, 0, 0)) CloseHandle(h); else g_travail = 0; }
// La page des succes : trois colonnes de cartes, qui defilent avec la croix, le stick, LB/RB ou la molette.
static int g_vue; static std::vector<s3::Succes> g_ls; static s3::Etat g_et; static int g_fs; static float g_def; static double g_tVue;
static void PageSucces(DL* d, float e, float xa, float xb, float ya, float yb, ImVec2 so, bool bouge, int pas, bool actif, bool clic) {
  ImFont *ft = g_titre ? g_titre : g_gras, *fg = g_gras ? g_gras : g_corps; int n = (int)g_ls.size(), ok = 0, pt = 0, tot = 0; for (auto& s : g_ls) { tot += s.points; if (s.gagne) ++ok, pt += s.points; }
  float x0 = xa + 34 * e, x1 = xb - 34 * e, y = ya + 22 * e, t = 44 * e; S ti = g_fr ? "SUCC\u00c8S" : "ACHIEVEMENTS"; ImVec2 m = Mesure(ft, t, ti); TitreBD(d, ft, t, {x0, y}, ti, kJaune, g_acc, 3 * e, 1); char b[96]; sprintf(b, g_fr ? "%d / %d     %d points sur %d" : "%d / %d     %d points out of %d", ok, n, pt, tot); float u = 22 * e; ImVec2 mb = Mesure(fg, u, b); Ecrit(d, fg, u, {x1 - mb.x, y + 4 * e}, C(kIvoire), b);
  float jx = x0 + m.x + 44 * e, jy = y + 36 * e; Pave(d, {jx, jy}, {x1, jy + 12 * e}, 4 * e, {.20f, .17f, .26f, 1}, kIvoire, 1.5f * e, 0, 1, 0); if (ok) Pave(d, {jx, jy}, {jx + (x1 - jx) * ok / n, jy + 12 * e}, 4 * e, kJaune, kNoir, 1.5f * e, 0, 1, 1); y += 72 * e;
  const int col = 3; float ec = 14 * e, w = (x1 - x0 - 26 * e - (col - 1) * ec) / col, h = 78 * e, ph = h + 12 * e, vis = yb - 14 * e - y; int rg = (n + col - 1) / col;
  if (actif) { int f = g_fs; if (pas == 1 && f >= col) f -= col; else if (pas == 2 && f / col < rg - 1) f = f + col < n ? f + col : n - 1; else if (pas == 3 && f % col) --f; else if (pas == 4 && f % col < col - 1 && f + 1 < n) ++f; int saut = 0; if (saut) { f += saut * col * (int)(vis / ph); if (f < 0) f = g_fs % col; if (f >= n) f = n - 1; } if (f != g_fs) g_fs = f, Fx(fxSurvol); }
  static float cible; float mol = fIO().MouseWheel, fin = rg * ph - 12 * e - vis; if (fin < 0) fin = 0; if (g_t - g_tVue < .05) cible = 0; if (mol) cible -= mol * ph; else if (pas) { float a = g_fs / col * ph; if (a < cible) cible = a; if (a + h > cible + vis) cible = a + h - vis; } if (cible < 0) cible = 0; if (cible > fin) cible = fin; g_def = Vers(g_def, cible, 14);
  fClip(d, {xa, y - 8 * e}, {xb, yb - 6 * e}, true);
  for (int i = 0; i < n; ++i) {
    auto& s = g_ls[i]; ImVec2 a(x0 + (i % col) * (w + ec), y + i / col * ph - g_def), z(a.x + w, a.y + h); if (z.y < y - 10 * e || a.y > yb) continue; bool su = so.x >= a.x && so.x < z.x && so.y >= a.y && so.y < z.y && so.y > y; if (su && bouge) g_fs = i; bool fo = i == g_fs; Anim& n1 = Animer(0x3a3b0000 + i, fo, s.gagne, false);
    Pave(d, a, z, 13 * e, s.gagne ? Mel({.20f, .09f, .32f, 1}, g_acc, .35f + .3f * n1.s) : Mel({.10f, .085f, .135f, 1}, {.16f, .14f, .21f, 1}, n1.s), s.gagne ? kIvoire : ImVec4(.34f, .30f, .42f, 1), 2 * e, 3 * e, 1, 0); if (s.gagne) Trame(d, {z.x - 150 * e, a.y + 2 * e}, {z.x - 14 * e, z.y - 2 * e}, {1, 1, 1, 1}, .13f, 14 * e, 5 * e, true);
    ImVec2 c(a.x + 46 * e, (a.y + z.y) * .5f); float ro = s.gagne ? (float)g_t * .25f : .2f; if (s.gagne) { Eclat(d, c, 25 * e, 36 * e, 12, ro, C(kNoir)); Eclat(d, c, 23 * e, 33 * e, 12, ro, C(kJaune)); } else Eclat(d, c, 23 * e, 33 * e, 12, ro, C({.24f, .21f, .30f, 1})); char p[8]; sprintf(p, "%d", s.points); float tp = 22 * e; m = Mesure(ft, tp, p); Ecrit(d, ft, tp, {c.x - m.x * .5f, c.y - m.y * .5f}, C(s.gagne ? kNoir : ImVec4(.55f, .50f, .62f, 1)), p);
    float tx = a.x + 92 * e, pl = z.x - 22 * e - tx, tn = 22 * e, td = 15.5f * e; S nm = s.nom[!g_fr].c_str(), de = s.texte[!g_fr].c_str(); m = Mesure(fg, tn, nm); if (m.x > pl) tn *= pl / m.x; Ecrit(d, fg, tn, {tx, a.y + 9 * e}, C(s.gagne ? kIvoire : ImVec4(.70f, .66f, .77f, 1)), nm); m = Mesure(g_corps, td, de); if (m.x > pl) td *= pl / m.x; Ecrit(d, g_corps, td, {tx, a.y + 34 * e}, C(s.gagne ? ImVec4(.90f, .87f, .95f, 1) : ImVec4(.55f, .51f, .62f, 1)), de);
    if (s.gagne) sprintf(b, g_fr ? "Gagn\u00e9 le %s" : "Earned on %s", s.date.c_str()); else if (s.genre != 1) sprintf(b, "%d / %d", s3::Avance(s, g_et), s.valeur); else strcpy(b, g_fr ? "Pas encore" : "Not yet"); Ecrit(d, g_corps, 13.5f * e, {tx, a.y + 55 * e}, C(s.gagne ? kJaune : ImVec4(.48f, .44f, .55f, 1)), b); if (fo && (g_padActif || su)) Cadre(d, a, z, 13 * e);
  }
  fDeclip(d); if (fin > 0) { float hx = x1 - 8 * e, hh = vis * vis / (vis + fin), hy = y + (vis - hh) * g_def / fin; oRectF(d, {hx, y}, {hx + 8 * e, y + vis}, C({1, 1, 1, 1}, .08f), 0, 0); oRectF(d, {hx, hy}, {hx + 8 * e, hy + hh}, C(g_acc), 0, 0); } (void)clic;
}
static DWORD WINAPI Generer(void*) { OptMettre("mua3_x2_coupe", "non"); if (!g_x2) { W f = Exe(); f = f.substr(0, f.rfind(L'\\')); Oublier(f); DeleteFileW((f + L"\\vulkan_starting.txt").c_str()); } int x = 0, r = Fg3(g_x2 ? 2 : 1, &x); 
#ifdef BANC
  x = !g_x2; r = 0;
#endif
  g_x2 = x; g_x2Err = r; InterlockedExchange(&g_travail, 0); return 0; }
// La page des DLC : ceux que la joueuse a installes avec le portage. On les coupe ou on les remet en changeant la fin de leur nom ; rien n'est lu, copie ni ajoute.
static int g_fDlc, g_dlcOk, g_dlcNon; static W Aoc() { W f = Exe(); size_t i = f.rfind(L'\\'); if (i == f.npos) return L""; f.resize(i); wchar_t g[600]; GetPrivateProfileStringW(L"paths", L"game_dir", L"game", g, 600, (f + L"\\mua3.ini").c_str()); return (wcschr(g, L':') ? W(g) : f + L"\\" + g) + L"\\aoc\\"; }
static void LireDlc(int changer) { W d = Aoc(); g_dlcOk = g_dlcNon = 0; for (int k = 0; k < 2; ++k) { std::vector<W> l; WIN32_FIND_DATAW q; HANDLE h = FindFirstFileW((d + L"0100*").c_str(), &q); const wchar_t* fin = k ? L".romfs.non" : L".romfs"; if (h == INVALID_HANDLE_VALUE) return; do { W n = q.cFileName; size_t t = wcslen(fin); if (!(q.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && n.size() > t && !_wcsicmp(n.c_str() + n.size() - t, fin)) l.push_back(n); } while (FindNextFileW(h, &q)); FindClose(h);
    for (auto& n : l) { bool non = k; if (changer == k + 1) { W b = k ? n.substr(0, n.size() - 4) : n + L".non"; if (MoveFileW((d + n).c_str(), (d + b).c_str())) non = !non; Journal("mua3 : dlc %ls %s", n.c_str(), non ? "coupe" : "remis"); } if (changer == 1 && k) continue; ++(non ? g_dlcNon : g_dlcOk); } } }
static void PageDlc(DL* d, float e, float xa, float xb, float ya, float yb, ImVec2 so, bool bouge, int pas, bool actif, bool valide) {
  int foc = g_fDlc; struct Sortie { int& f; ~Sortie() { g_fDlc = f; } } sortie{foc}; ImFont *ft = g_titre ? g_titre : g_gras, *fg = g_gras ? g_gras : g_corps; float x0 = xa + 40 * e, x1 = xb - 40 * e, y = ya + 24 * e, cx = (xa + xb) * .5f, t = 46 * e; ImVec2 m; TitreBD(d, ft, t, {x0, y}, "DLC", kJaune, g_acc, 3 * e, 1);
  bool la = g_dlcOk + g_dlcNon > 0, oui = g_dlcOk > 0; { S s = la ? "EXPANSION PASS" : g_fr ? "PAS DE DLC INSTALL\u00c9" : "NO DLC INSTALLED"; float u = 22 * e; m = Mesure(fg, u, s); ImVec4 f = !la ? ImVec4(.26f, .23f, .31f, 1) : oui ? ImVec4(.06f, .47f, .25f, 1) : ImVec4(.72f, .34f, .03f, 1); std::string r = s; if (la) r += oui ? (g_fr ? " : ACTIV\u00c9" : ": ON") : g_fr ? " : COUP\u00c9" : ": OFF"; m = Mesure(fg, u, r.c_str()); Pave(d, {x1 - m.x - 48 * e, y + 4 * e}, {x1, y + m.y + 20 * e}, 10 * e, f, kIvoire, 2 * e, 4 * e, 1, .6f); Ecrit(d, fg, u, {x1 - m.x - 24 * e, y + 12 * e}, C(kIvoire), r.c_str()); } y += 84 * e;
  static const struct { S n, t[2], h[2]; ImVec4 c; } k[3] = {{"CURSE OF THE VAMPIRE", {"Marvel Knights  -  nouveau mode Gauntlet", "Marvel Knights  -  new Gauntlet mode"}, {"Punisher, Blade, Moon Knight, Morbius", "Punisher, Blade, Moon Knight, Morbius"}, {.62f, .10f, .16f, 1}}, {"RISE OF THE PHOENIX", {"X-Men  -  nouveau mode Danger Room", "X-Men  -  new Danger Room mode"}, {"Phoenix, Gambit, Iceberg, Cable", "Phoenix, Gambit, Iceman, Cable"}, {.80f, .42f, .04f, 1}}, {"SHADOW OF DOOM", {"Fantastic Four  -  nouvelle histoire", "Fantastic Four  -  new story"}, {"Monsieur Fantastique, la Femme Invisible, la Torche Humaine, la Chose, Docteur Fatalis", "Mister Fantastic, Invisible Woman, Human Torch, The Thing, Doctor Doom"}, {.08f, .36f, .62f, 1}}};
  float bh = 50 * e, by = yb - bh - 62 * e, ec = 18 * e, h = (by - 30 * e - y - 2 * ec) / 3; if (h > 128 * e) h = 128 * e; for (auto& q : k) { ImVec4 c = oui ? q.c : ImVec4(.17f, .15f, .22f, 1); Pave(d, {x0, y}, {x1, y + h}, 16 * e, c, oui ? kIvoire : ImVec4(.40f, .36f, .48f, 1), 2.5f * e, 5 * e, 1, 0); if (oui) Trame(d, {x1 - 420 * e, y + 3 * e}, {x1 - 18 * e, y + h - 3 * e}, {1, 1, 1, 1}, .15f, 16 * e, 6 * e, true); float f = h / (128 * e), lp = x1 - x0 - 70 * e, tx = x0 + 34 * e, u = 38 * e * f; ImVec4 g = oui ? kIvoire : ImVec4(.66f, .62f, .74f, 1);
    Ecrit(d, ft, u, {tx + 2 * e, y + 14 * e * f + 2 * e}, C(kNoir), q.n); Ecrit(d, ft, u, {tx, y + 14 * e * f}, C(oui ? kJaune : g), q.n); u = 21 * e * f; m = Mesure(fg, u, q.h[!g_fr]); if (m.x > lp) u *= lp / m.x; Ecrit(d, fg, u, {tx, y + 58 * e * f}, C(g), q.h[!g_fr]); u = 16 * e * f; Ecrit(d, g_corps, u, {tx, y + 91 * e * f}, C(g), q.t[!g_fr]); y += h + ec; }
  int nb = la ? 2 : 1; if (foc >= nb) foc = 0; int nf = foc; if (actif && pas > 2 && nb == 2) nf = pas == 4; ImGuiIO& io = fIO(); int fait = -1; float w = 380 * e, gap = 30 * e; for (int i = 0; i < nb; ++i) { bool aj = i == nb - 1; ImVec2 a(cx - (nb * w + (nb - 1) * gap) * .5f + i * (w + gap), by), b(a.x + w, by + bh); bool su = actif && so.x >= a.x && so.x < b.x && so.y >= a.y && so.y < b.y; if (su && bouge) nf = i; if (su && io.MouseClicked[0]) fait = i; Anim& n = Animer(0x3a3c0001 + i, su || nf == i, false, su && io.MouseDown[0]); bool pl = !aj && !oui;
    Pave(d, a, b, 13 * e, pl ? Mel(g_acc, g_chaud, n.s * .5f) : Mel(kBouton, kBoutonS, n.s), Mel({.42f, .38f, .50f, 1}, kIvoire, n.s), 2 * e, 4 * e, 1, pl ? .8f : 0); S tx = aj ? (g_fr ? "AJOUTER UN DLC..." : "ADD A DLC...") : oui ? (g_fr ? "COUPER LES DLC" : "TURN DLC OFF") : g_fr ? "REMETTRE LES DLC" : "TURN DLC ON"; float u = 22 * e; m = Mesure(fg, u, tx); Ecrit(d, fg, u, {(a.x + b.x - m.x) * .5f, by + (bh - m.y) * .5f}, C(kIvoire), tx); if (actif && nf == i && g_padActif) Cadre(d, a, b, 13 * e); }
  { S tx = g_fr ? "Ajouter : le lanceur du portage s'ouvre. Va sur sa page MODS, puis ADD MOD OR DLC, et choisis le DLC de ton jeu." : "Add: the port's own launcher opens. Go to its MODS page, then ADD MOD OR DLC, and choose the DLC of your game."; float u = 16 * e, lp = x1 - x0; m = Mesure(g_corps, u, tx); if (m.x > lp) u *= lp / m.x, m = Mesure(g_corps, u, tx); Ecrit(d, g_corps, u, {cx - m.x * .5f, by + bh + 20 * e}, C({.80f, .77f, .86f, 1}), tx); }
  if (nf != foc) foc = nf, Fx(fxSurvol); if (valide) fait = foc; if (fait < 0) return; Fx(fxValider); if (fait < nb - 1) LireDlc(oui ? 1 : 2); else { W f = Exe(), r = f.substr(0, f.rfind(L'\\')); ShellExecuteW(0, 0, (r + L"\\MUA3 Launcher.exe").c_str(), 0, r.c_str(), SW_SHOWNORMAL); }
}
#include "page3.inc"
