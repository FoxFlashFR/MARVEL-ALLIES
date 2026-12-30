// ---------------------------------------------------------------- textes et menus du jeu : prepares sur place, tout seuls
// donnees.mua ne contient que des differences. Des que le jeu est installe depuis l'ISO du joueur, le lanceur en tire patch.dat puis l'applique dans la langue choisie.
#include "fabrique.h"
namespace prep {
static const long long kLoose = 72902307;  // taille du fichier d'origine : le jeu vient d'etre (re)installe
static volatile LONG g_etape, g_pour; static bool g_rate; static HANDLE g_ps; static char g_vise_[64]; static unsigned g_crc; static int g_autres;  // etape : 0 rien, 1 remise des originaux, 2 calcul, 3 calcul fini, 4 calcul rate
static bool Tout(const wchar_t* p, fab::Oct& o, size_t maxi = 1u << 28) { FILE* f = _wfopen(p, L"rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); if (n < 0) n = 0; if ((size_t)n > maxi) n = (long)maxi; o.resize(n); bool ok = fread(o.data(), 1, n, f) == (size_t)n; fclose(f); return ok; }
static bool Poser(const wchar_t* nom, const void* d, size_t n) { wchar_t p[MAX_PATH + 40], t[MAX_PATH + 48]; CheminPatch(p, nom); swprintf(t, MAX_PATH + 48, L"%ls.tmp", p); FILE* f = _wfopen(t, L"wb"); if (!f) return false; bool ok = fwrite(d, 1, n, f) == n; ok = !fclose(f) && ok; return ok && MoveFileExW(t, p, MOVEFILE_REPLACE_EXISTING); }
static bool La(const wchar_t* p, long long* n = 0) { WIN32_FILE_ATTRIBUTE_DATA a; if (!GetFileAttributesExW(p, GetFileExInfoStandard, &a) || a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) return false; if (n) *n = (long long)a.nFileSizeHigh << 32 | a.nFileSizeLow; return true; }
static void Jeu(wchar_t* p, const wchar_t* f) { GetModuleFileNameW(g_moi, p, MAX_PATH); wcscpy(wcsrchr(p, L'\\') + 1, L"game\\mua2\\"); wcscat(p, f); }
static void Voulu(char* o) { char a[16] = "16:9"; if (!Reglage(L"user_data\\mua2\\game_settings.toml", "mua_aspect_ratio", a, 16)) Reglage(L"user_data\\settings.toml", "mua_aspect_ratio", a, 16); sprintf(o, "%08x %s %d", g_crc, g_fr ? "fr" : "en", !strcmp(a, "21:9")); }
static DWORD WINAPI Fil(void*) {
  wchar_t p[MAX_PATH + 40]; CheminPatch(p, L"donnees.mua"); fab::Oct d, pa, o; int n = -1; g_autres = 0;
  try { if (Tout(p, d)) n = fab::Fabriquer(d, [](const std::string& r) { wchar_t w[MAX_PATH + 300], q[260]; int k = MultiByteToWideChar(CP_UTF8, 0, r.c_str(), -1, q, 260); if (!k) *q = 0; for (wchar_t* c = q; *c; ++c) if (*c == L'/') *c = L'\\'; Jeu(w, q); if (!wcsncmp(q, L"dlc\\", 4)) { GetModuleFileNameW(g_moi, w, MAX_PATH); wcscpy(wcsrchr(w, L'\\') + 1, L"user_data\\mua2\\0000000000000000\\4156082F\\00000002\\"); wcscat(w, q + 4); } return _wfopen(w, L"rb"); }, [](int i, int nb) { g_pour = 100 * i / nb; }, pa, o, g_autres); } catch (...) { n = -1; }
  bool ok = n > 0 && Poser(L"patch.dat", pa.data(), pa.size()) && Poser(L"origine.dat", o.data(), o.size()); Journal("textes : %d fichiers prepares, %d differents (%d)", n, g_autres, ok); InterlockedExchange(&g_etape, ok ? 3 : 4); return 0;
}
static void Calcul() { g_etape = 2; g_pour = 0; if (HANDLE t = CreateThread(0, 0, Fil, 0, 0, 0)) CloseHandle(t); else g_etape = 4; }
static HANDLE Script(const wchar_t* action) {
  wchar_t p[MAX_PATH + 40], sy[MAX_PATH], cmd[1200]; CheminPatch(p, L"patch.ps1"); GetSystemDirectoryW(sy, MAX_PATH); swprintf(cmd, 1200, L"\"%ls\\WindowsPowerShell\\v1.0\\powershell.exe\" -NoProfile -ExecutionPolicy Bypass -File \"%ls\" -Action %ls -SansPause -Lanceur", sy, p, action);
  STARTUPINFOW si = {}; si.cb = sizeof si; PROCESS_INFORMATION pi = {}; if (!CreateProcessW(0, cmd, 0, 0, FALSE, CREATE_NO_WINDOW, 0, 0, &si, &pi)) return 0; CloseHandle(pi.hThread); return pi.hProcess;
}
static void Fini(bool ok) {  // apres l'application d'une langue
  if (ok) { char v[64]; Voulu(v); if (!strcmp(v, g_vise_) || !g_vise_[0]) Poser(L"etat.txt", v, strlen(v)); else Poser(L"etat.txt", g_vise_, strlen(g_vise_)); g_rate = false; } else g_rate = true; g_vise_[0] = 0;
}
static bool SansJeu() { wchar_t p[MAX_PATH + 60]; Jeu(p, L"default.xex"); if (!La(p)) return true; CheminPatch(p, L"patch.dat"); return !La(p); }  // ou jeu la mais textes pas encore prepares : Pas() s'en charge dans la bonne langue
static bool Noter(bool fr) { return Poser(L"langue.txt", fr ? "fr" : "en", 2); }
static bool g_vite, g_vu = true;
// Le format d'image vient d'etre change et JOUER est presse tout de suite : il faut enregistrer, remettre les menus au bon format, puis lancer.
static bool AvantJouer() {
  if (g_jeu != 2 || !g_regl || g_rate || !g_crc) return false; char a[16] = "", e[64] = {}; if (!Lire((Reglages*)g_regl, "mua_aspect_ratio", a, 16)) return false; wchar_t p[MAX_PATH + 40]; CheminPatch(p, L"etat.txt"); fab::Oct b; if (!Tout(p, b, 63) || b.size() < 13) return false; memcpy(e, b.data(), b.size());
  if ((e[12] == '1') == !strcmp(a, "21:9")) return false; Journal("textes : format %s choisi juste avant de jouer", a); return true;
}
static void Pas() {  // une fois par image, dans le lanceur
  static DWORD der; static bool lu, actif; if (g_etape == 1) { if (WaitForSingleObject(g_ps, 0) != WAIT_OBJECT_0) return; CloseHandle(g_ps); g_ps = 0; Calcul(); return; }
  if (g_etape == 2) return; if (g_etape == 3) { g_etape = 0; g_occupe = false; Voulu(g_vise_); ChangerLangue(g_fr); return; } if (g_etape == 4) { g_etape = 0; g_occupe = false; g_rate = true; g_langRate = true; return; }
  if (g_occupe || g_lang || g_rate || (!g_vite && GetTickCount() - der < 1500)) return; if (g_vite) g_vite = false, g_vu = true; der = GetTickCount(); wchar_t p[MAX_PATH + 60];
  if (!lu) { lu = true; CheminPatch(p, L"donnees.mua"); fab::Oct e; if (Tout(p, e, 20) && e.size() == 20 && !memcmp(e.data(), "MUADELT1", 8)) { memcpy(&g_crc, &e[16], 4); actif = true; } } if (!actif) return;
  Jeu(p, L"default.xex"); if (!La(p)) return; Jeu(p, L"packages\\generated\\loosefiles.pak"); long long n = 0; if (!La(p, &n)) return; CheminPatch(p, L"patch.dat"); bool pat = La(p); char v[64], e[64] = {}; Voulu(v); CheminPatch(p, L"etat.txt"); fab::Oct b; if (Tout(p, b, 63)) memcpy(e, b.data(), b.size());
  bool memeCrc = pat && !strncmp(e, v, 8), neuf = n == kLoose; if (memeCrc && !strcmp(e, v) && !neuf) return;  // tout est a jour
  static int essais; if (memeCrc && neuf && ++essais > 2) { g_rate = g_langRate = true; Journal("textes : le jeu reste inchange, abandon"); return; }
  if (memeCrc) { strcpy(g_vise_, v); Journal("textes : a remettre (%s -> %s%s)", e, v, neuf ? ", jeu reinstalle" : ""); ChangerLangue(g_fr); return; }
  Journal("textes : preparation (%s)", v); g_occupe = true; g_langVoulue = g_fr; g_ps = Script(L"restaurer"); if (g_ps) g_etape = 1; else Calcul();
}
}  // namespace prep
