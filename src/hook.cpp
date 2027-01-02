// version.dll (relais) - ajoute TAA, Frame generation et Bandes noires au menu Graphics du lanceur,
// et laisse Marvel Ultimate Alliance 2 garder son anti-aliasing 2x au-dela de 1280x720 (requis par FSR 3.1 / DLSS).
// Tout est fait en memoire : aucun fichier du recompilateur n'est modifie. Supprimer version.dll suffit a tout enlever.
#include <windows.h>
#include <shellapi.h>
#include <dxgi.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

#ifndef UP
#define UP "fsr3"
#endif
#ifndef UPD
#define UPD "dlss"
#endif
static HMODULE g_moi;
static void Journal(const char* f, ...) {
  char m[600]; va_list a; va_start(a, f); int n = vsnprintf(m, sizeof m - 3, f, a); va_end(a);
  if (n < 0) return; if (n > (int)sizeof m - 3) n = sizeof m - 3; m[n++] = '\r'; m[n++] = '\n';
  wchar_t p[MAX_PATH]; DWORD l = GetModuleFileNameW(g_moi, p, MAX_PATH); if (!l || l >= MAX_PATH - 20) return;
  wchar_t* s = wcsrchr(p, L'\\'); if (!s) return; wcscpy(s + 1, L"marvel-allies.log");
  HANDLE h = CreateFileW(p, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_ALWAYS, 0, 0);
  if (h == INVALID_HANDLE_VALUE) return; DWORD w; WriteFile(h, m, n, &w, 0); CloseHandle(h);
}

static bool g_sansTaille;  // plein ecran : la taille de la fenetre ne sert a rien, on la cache
#include "style.inc"
// ---------------------------------------------------------------- NVIDIA Smooth Motion (NVAPI DRS)
namespace nv {
typedef void* H; typedef uint32_t u;
struct Chaine { wchar_t s[2048]; };
struct Profil { u version; Chaine nom; u gpu, predefini, apps, reglages; };
struct App { u version, predefini; Chaine nom, titre, lanceur, dossier; u bits; Chaine ligne; };
struct Reglage { u version; Chaine nom; u id, type, lieu, courantPre, preValide; union { u v; BYTE b[4100]; } pre; union { u v; BYTE b[4100]; } cour; };
static_assert(sizeof(Profil) == 4116 && sizeof(App) == 20492 && sizeof(Reglage) == 12320, "tailles NVAPI");
static void* (*Q)(u);
static const u kSM = 0xB0D384C0, kAPI = 0xB0CC0875;
static const wchar_t* kNom = L"Marvel Ultimate Alliance (PC)";
// mode 0 lire, 1 activer, 2 couper ; etat rendu dans *etat ; retour 0 = ok, sinon code NVAPI (-9999 : pas de pilote, -9998 : trop ancien)
static int Aller(const wchar_t* exe, int mode, int* etat) {
  *etat = 0;
  if (!Q) { HMODULE m = LoadLibraryW(L"nvapi64.dll"); if (m) Q = (void* (*)(u))(void*)GetProcAddress(m, "nvapi_QueryInterface"); }
  if (!Q) return -9999;
  auto ini = (int (*)())Q(0x0150E828);
  auto ver = (int (*)(u*, char*))Q(0x2926AAAD);
  auto cs = (int (*)(H*))Q(0x0694D52E); auto ds = (int (*)(H))Q(0xDAD9CFF8);
  auto ls = (int (*)(H))Q(0x375DBD6B); auto ss = (int (*)(H))Q(0xFCBC7E14);
  auto fa = (int (*)(H, const wchar_t*, H*, App*))Q(0xEEE566B2);
  auto fp = (int (*)(H, const wchar_t*, H*))Q(0x7E4A9A0B);
  auto cp = (int (*)(H, Profil*, H*))Q(0xCC176068); auto ca = (int (*)(H, H, App*))Q(0x4347A9DE);
  void* s1 = Q(0x8A2CF5F5); if (!s1) s1 = Q(0x577DD202); auto st = (int (*)(H, H, Reglage*, u, u))s1;
  void* g1 = Q(0xEA99498D); if (!g1) g1 = Q(0x73BF8338); auto gt = (int (*)(H, H, u, Reglage*, u*))g1;
  if (!ini || !cs || !ds || !ls || !ss || !fa || !fp || !cp || !ca || !st || !gt) return -9998;
  int r = ini(); if (r) return r;
  u v = 0; char br[64] = {}; if (ver && !ver(&v, br) && v < 57186) return -9998;
  H s = 0; if ((r = cs(&s))) return r;
  static Chaine nomExe; memset(&nomExe, 0, sizeof nomExe); wcsncpy(nomExe.s, exe, 2047);
  static Chaine nomPro; memset(&nomPro, 0, sizeof nomPro); wcscpy(nomPro.s, !_wcsicmp(exe, L"mua3.exe") ? L"Marvel Ultimate Alliance 3 (PC)" : kNom);
  App* a = (App*)calloc(1, sizeof(App)); Reglage* g = (Reglage*)calloc(1, sizeof(Reglage)); Profil* q = (Profil*)calloc(1, sizeof(Profil));
  a->version = sizeof(App) | 4 << 16; g->version = sizeof(Reglage) | 1 << 16; q->version = sizeof(Profil) | 1 << 16;
  H p = 0;
  do {
    if ((r = ls(s))) break;
    r = fa(s, nomExe.s, &p, a);
    if (r == -166) {
      if (mode != 1) { r = 0; break; }
      r = fp(s, nomPro.s, &p);
      if (r == -163) { q->nom = nomPro; r = cp(s, q, &p); }
      if (r) break;
      memset(a, 0, sizeof *a); a->version = sizeof(App) | 4 << 16; a->nom = nomExe; a->titre = nomPro;
      if ((r = ca(s, p, a))) break;
    } else if (r) break;
    if (mode) {
      g->id = kSM; g->cour.v = mode == 1; if ((r = st(s, p, g, 0, 0))) break;
      if (mode == 1) { g->id = kAPI; g->cour.v = 7; if ((r = st(s, p, g, 0, 0))) break; }
      if ((r = ss(s))) break;
    }
    memset(g, 0, sizeof *g); g->version = sizeof(Reglage) | 1 << 16; u x = 0;
    r = gt(s, p, kSM, g, &x); if (r == -160) r = 0; else if (!r) *etat = g->cour.v == 1;
  } while (0);
  free(a); free(g); free(q); ds(s); return r;
}
// etat du G-SYNC sur un ecran : -1 inconnu, sinon bit 0 active, bit 1 possible, bit 2 demande, bit 4 en cours
static int Vrr(const wchar_t* ecran) {
  if (!Q) { HMODULE m = LoadLibraryW(L"nvapi64.dll"); if (m) Q = (void* (*)(u))(void*)GetProcAddress(m, "nvapi_QueryInterface"); } if (!Q) return -1;
  auto ini = (int (*)())Q(0x0150E828); auto idp = (int (*)(const char*, u*))Q(0xAE457190); auto inf = (int (*)(u, u*))Q(0xDF8FDA57); if (!ini || !idp || !inf || ini()) return -1;
  char n[40]; WideCharToMultiByte(CP_ACP, 0, ecran, -1, n, 40, 0, 0); u id = 0, v[6] = {24 | 1 << 16}; if (idp(n, &id) || inf(id, v)) return -1; return v[1] & 31;
}
// charge de la carte graphique ; rend combien de fois plus d'images elle pourrait faire (0 si inconnu)
static float Charge(volatile float* pct) {
  static int etat; static H g[64]; static int (*fc)(H, u*); static int (*fq)(H, u*); if (etat < 0) return 0;
  if (!etat) { etat = -1; if (!Q) { HMODULE m = LoadLibraryW(L"nvapi64.dll"); if (m) Q = (void* (*)(u))(void*)GetProcAddress(m, "nvapi_QueryInterface"); } if (!Q) return 0; auto ini = (int (*)())Q(0x0150E828); auto en = (int (*)(H*, u*))Q(0xE5AC921F); fc = (int (*)(H, u*))Q(0x60DED2ED); fq = (int (*)(H, u*))Q(0xDCB616C3); u n = 0; if (!ini || !en || !fc || ini() || en(g, &n) || !n) return 0; etat = 1; }
  u v[18] = {72 | 1 << 16}; if (fc(g[0], v) || !(v[2] & 1)) return 0; float p = (float)v[3]; if (p < 1 || p > 100) return 0; *pct = p; float k = 1;
  if (fq) { u a[66] = {264 | 2 << 16}, b[66] = {264 | 2 << 16}; b[1] = 2; if (!fq(g[0], a) && !fq(g[0], b) && a[3] && b[3] && b[3] > a[3]) k = (float)b[3] / a[3]; if (k > 2.5f) k = 2.5f; }
  return 100 / p * k;
}
static bool Memoire(float* occupee, float* totale) {  // memoire de la carte, tous programmes compris, en Go
  static int etat; static H g[64]; static int (*fm)(H, u*); if (etat < 0) return false;
  if (!etat) { etat = -1; if (!Q) return false; auto en = (int (*)(H*, u*))Q(0xE5AC921F); fm = (int (*)(H, u*))Q(0x07F9B368); u n = 0; if (!en || !fm || en(g, &n) || !n) return false; etat = 1; }
  u v[6] = {24 | 2 << 16}; if (fm(g[0], v) || !v[1] || v[5] > v[1]) return false; *totale = v[1] / 1048576.f; *occupee = (v[1] - v[5]) / 1048576.f; return true;
}
}  // namespace nv

// rundll32 "...\version.dll",FrameGen <exe> <mode> : meme chose avec les droits administrateur
extern "C" __declspec(dllexport) void CALLBACK FrameGenW(HWND, HINSTANCE, LPWSTR ligne, int) {
  wchar_t exe[260] = {}; int mode = 0, e;
  if (swscanf(ligne, L"%259ls %d", exe, &mode) == 2 && (mode == 1 || mode == 2)) Journal("frame generation (admin) %d : %d", mode, nv::Aller(exe, mode, &e));
}

// ---------------------------------------------------------------- lanceur
struct Vue { const char* p; size_t n; };                       // std::string_view (MSVC)
struct Txt { union { char b[16]; char* p; }; size_t n, cap; };  // std::string (MSVC)
struct Vec { const void *d, *f, *c; };                         // std::vector (MSVC)
static Txt T(const char* s) { Txt t; memset(&t, 0, sizeof t); t.n = strlen(s); t.cap = 15; if (t.n > 15) t.n = 15; memcpy(t.b, s, t.n); return t; }

static BYTE* g_base;
static void (*Ligne)(void*, const char*, const char*);
static int (*Boutons)(void*, const char*, const Vec*, int);

struct Reglages { void** vt; };
static bool Reglage(const wchar_t* f, const char* cle, char* out, size_t t) {  // lit « cle = valeur » dans un fichier de reglages
  wchar_t p[MAX_PATH + 60]; GetModuleFileNameW(g_moi, p, MAX_PATH); wcscpy(wcsrchr(p, L'\\') + 1, f); char b[65536]; DWORD n = 0; HANDLE h = CreateFileW(p, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return false;
  ReadFile(h, b, sizeof b - 1, &n, 0); CloseHandle(h); b[n] = 0; size_t l = strlen(cle);
  for (char* s = b; s && *s; s = strchr(s, '\n'), s = s ? s + 1 : 0) if (!strncmp(s, cle, l)) { char* v = s + l; while (*v == ' ') ++v; if (*v != '=') continue; ++v; while (*v == ' ' || *v == '"') ++v; size_t i = 0; while (*v && *v != '"' && *v != '\r' && *v != '\n' && *v != ' ' && i < t - 1) out[i++] = *v++; out[i] = 0; return true; }
  return false;
}
static void CheminPatch(wchar_t* p, const wchar_t* f) { GetModuleFileNameW(g_moi, p, MAX_PATH); wcscpy(wcsrchr(p, L'\\') + 1, L"marvel-allies\\"); wcscat(p, f); }
// Options propres au patch : dans patch-fr\\options.ini. Surtout pas dans les reglages du lanceur : il refuse d'enregistrer (et donc de lancer le jeu) s'il y trouve un nom inconnu.
static bool Opt(const char* cle, char* out, size_t t) { wchar_t p[MAX_PATH + 40], c[48], v[32]; CheminPatch(p, L"options.ini"); swprintf(c, 48, L"%hs", cle); GetPrivateProfileStringW(L"options", c, L"", v, 32, p); size_t i = 0; for (; v[i] && i < t - 1; ++i) out[i] = (char)v[i]; out[i] = 0; return i > 0; }
static struct { char c[48], v[32]; } g_opt[48]; static int g_nOpt;
static char* OptCase(const char* cle) { for (int i = 0; i < g_nOpt; ++i) if (!strcmp(g_opt[i].c, cle)) return g_opt[i].v; if (g_nOpt == 48) return 0; auto& x = g_opt[g_nOpt++]; strncpy(x.c, cle, 47); Opt(cle, x.v, 32); return x.v; }
static void OptMettre(const char* cle, const char* v) { if (char* x = OptCase(cle)) { strncpy(x, v, 31); wchar_t p[MAX_PATH + 40], c[48], w[32]; CheminPatch(p, L"options.ini"); swprintf(c, 48, L"%hs", cle); swprintf(w, 32, L"%hs", v); if (!WritePrivateProfileStringW(L"options", c, w, p)) Journal("option %s non enregistree (%lu)", cle, GetLastError()); } }
// Le lanceur ne relit que ses propres reglages : les options ajoutees sont donc relues ici, une fois, dans le fichier.
static const char* Garde(const char* cle) {
  static struct { char c[48], v[32]; bool la; } t[24]; static int n; for (int i = 0; i < n; ++i) if (!strcmp(t[i].c, cle)) return t[i].la ? t[i].v : 0;
  if (n == 24) return 0; auto& x = t[n++]; strncpy(x.c, cle, 47); x.la = Reglage(L"user_data\\settings.toml", cle, x.v, 32); return x.la ? x.v : 0;
}
static bool Lire(Reglages* r, const char* cle, char* out, size_t t) {
  if (!strncmp(cle, "patch_", 6)) { char* x = OptCase(cle); strncpy(out, x ? x : "", t - 1); out[t - 1] = 0; return *out != 0; }
  Vue k = {cle, strlen(cle)}, d = {"", 0}; Txt s; memset(&s, 0, sizeof s);
  ((Txt * (*)(Reglages*, Txt*, Vue*, Vue*)) r->vt[1])(r, &s, &k, &d);
  const char* p = s.cap > 15 ? s.p : s.b; size_t n = s.n < t - 1 ? s.n : t - 1; memcpy(out, p, n); out[n] = 0; if (n) return true;
  if (const char* v = Garde(cle)) { strncpy(out, v, t - 1); out[t - 1] = 0; return *out != 0; } return false;
}
static void Ecrire(Reglages* r, const char* cle, const char* v) {
  if (!strncmp(cle, "patch_", 6)) return OptMettre(cle, v);
  Vue k = {cle, strlen(cle)}; Txt s = T(v);
  ((void (*)(Reglages*, Vue*, Txt*)) r->vt[2])(r, &k, &s);
}
static int Choisir(void* ui, const char* id, const char* const* noms, int n, int sel) {
  static Txt t[8]; for (int i = 0; i < n; ++i) t[i] = T(noms[i]);
  Vec v = {t, t + n, t + n}; return Boutons(ui, id, &v, sel);
}

static void LireFgVite();
static wchar_t g_exe[64]; static int g_fg, g_fgErr; static HANDLE g_admin; static bool g_fgLu;
static void LireFg() { g_fgErr = nv::Aller(g_exe, 0, &g_fg); g_fgLu = true; }
static void ChangerFg(int actif) {
  int e = 0, r = nv::Aller(g_exe, actif ? 1 : 2, &e);
  Journal("frame generation %ls -> %d : code %d, etat %d", g_exe, actif, r, e);
  if (r == -137) {
    static wchar_t dll[MAX_PATH], arg[MAX_PATH + 120]; GetModuleFileNameW(g_moi, dll, MAX_PATH);
    swprintf(arg, MAX_PATH + 120, L"\"%ls\",FrameGen %ls %d", dll, g_exe, actif ? 1 : 2);
    SHELLEXECUTEINFOW x = {}; x.cbSize = sizeof x; x.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC; x.lpVerb = L"runas"; x.lpFile = L"rundll32.exe"; x.lpParameters = arg; x.nShow = SW_HIDE;
    if (ShellExecuteExW(&x)) { g_admin = x.hProcess; return; }
  }
  g_fg = e; g_fgErr = r;
}

static int Fg3(int mode, int* etat) {  // la meme chose pour MUA 3, dans son propre profil
  int r = nv::Aller(L"mua3.exe", mode, etat); if (mode) Journal("mua3 : generation %d : code %d, etat %d", mode, r, *etat); if (r != -137 || !mode) return r;
  wchar_t dll[MAX_PATH], arg[MAX_PATH + 120]; GetModuleFileNameW(g_moi, dll, MAX_PATH); swprintf(arg, MAX_PATH + 120, L"\"%ls\",FrameGen mua3.exe %d", dll, mode); SHELLEXECUTEINFOW x = {}; x.cbSize = sizeof x; x.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC; x.lpVerb = L"runas"; x.lpFile = L"rundll32.exe"; x.lpParameters = arg; x.nShow = SW_HIDE;
  if (!ShellExecuteExW(&x)) return r; if (x.hProcess) WaitForSingleObject(x.hProcess, 30000), CloseHandle(x.hProcess); return nv::Aller(L"mua3.exe", 0, etat);
}
struct Etat { char aa[32], up[32], q[32], jeu[32], ech[16], ani[16], eff[32], net[32], tr[16], om[16], om2[16], mem[16], mdl[16], as[16], ba[16], mo[16]; };
static void Tout(Reglages* r, Etat& e) {
  auto L = [&](const char* k, char* o, size_t n, const char* def) { if (!Lire(r, k, o, n)) strcpy(o, def); };
  L("swap_post_effect", e.aa, 32, "none"); L("mua_upscaler", e.up, 32, "off"); L("mua_upscale_quality", e.q, 32, "native"); L("mua_game", e.jeu, 32, "mua2"); L("resolution_scale", e.ech, 16, "1"); L("anisotropic_override", e.ani, 16, "3");
  L("present_effect", e.eff, 32, "bilinear"); L("present_cas_additional_sharpness", e.net, 32, "0"); L("present_dither", e.tr, 16, "false"); L("d3d12_dlss_pre_scene_native", e.om, 16, "true"); L("d3d12_dlss_pre_scene_scale", e.om2, 16, "true");
  L("texture_cache_memory_limit_soft", e.mem, 16, "384"); L("d3d12_dlss_preset", e.mdl, 16, "0"); L("async_shader_compilation", e.as, 16, "true"); L("present_letterbox", e.ba, 16, "true"); L("render_target_path_d3d12", e.mo, 16, "rov");
}
static bool Egal(const char* a, const char* b) { return !strcmp(a, b); }
// --- profils tout prets, en haut de la page
struct Profil { const char *ech, *aa, *up, *ql, *ani, *eff, *net, *tr, *om, *mem, *memd, *mo; };
static const Profil kProfils[] = {{"1", "fxaa", "off", "native", "4", "bilinear", "0", "false", "true", "384", "768", "rov"}, {"2", "fxaa_extreme", "off", "native", "5", "bilinear", "0", "true", "true", "2048", "4096", "rov"},
                                  {"2", "none", "fsr3", "quality", "5", "bilinear", "0", "true", "true", "2048", "4096", "rtv"}, {"2", "fxaa_extreme", "off", "native", "5", "cas", "0", "true", "true", "4096", "8192", "rtv"}};
static int Palier() { DEVMODEW d = {}; d.dmSize = sizeof d; int hz = EnumDisplaySettingsW(0, ENUM_CURRENT_SETTINGS, &d) ? d.dmDisplayFrequency : 60, m = 60; for (int x : {60, 90, 120, 144, 180, 240}) if (x <= hz + 1) m = x; return m; }
static bool Memes(const Etat& e, const Profil& p) {
  bool tempo = Egal(p.up, "fsr3"), up = tempo ? (Egal(e.up, "fsr3") || Egal(e.up, "dlss")) && Egal(e.q, p.ql) : Egal(e.up, "off");
  return up && Egal(e.mo, p.mo) && Egal(e.ech, p.ech) && Egal(e.aa, p.aa) && Egal(e.ani, p.ani) && Egal(e.tr, p.tr) && Egal(e.om, p.om) && Egal(e.mem, p.mem) && (tempo || Egal(e.eff, p.eff));
}
static bool (*Liste)(void*, const char*, const char*, const char*, const char*, const Vec*);
static bool Radeon() { static int v = -1; if (v < 0) { v = 0; DISPLAY_DEVICEW d; d.cb = sizeof d; for (DWORD i = 0; EnumDisplayDevicesW(0, i, &d, 0); ++i) if (d.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE && wcsstr(d.DeviceID, L"VEN_1002")) v = 1; } return v; }
static bool HautGraphismes(void* ui, const char* a, const char* b, const char* c, const char* d, const Vec* v) {
  Reglages* r = *(Reglages**)(*(BYTE**)ui + 0x1e0); Etat e; Tout(r, e); int sel = -1; for (int i = 0; i < 4; ++i) if (Memes(e, kProfils[i])) sel = i;
  Ligne(ui, "Quick profile", "Sets everything below in one click. Balanced: steady 60 FPS. Beautiful: DLSS or FSR 3.1 with the fast engine. Ultra: fast engine and best details.");
  static const char* const n[] = {"Smooth", "Balanced", "Beautiful", "Ultra"}; int k = Choisir(ui, "patch_profil", n, 4, sel);
  if (k >= 0) {
    const Profil& p = kProfils[k]; bool dlss = Egal(e.up, "dlss") && Egal(p.up, "fsr3");
    Ecrire(r, "resolution_scale", p.ech); Ecrire(r, "swap_post_effect", p.aa); Ecrire(r, "mua_upscale_quality", p.ql); if (!dlss) Ecrire(r, "mua_upscaler", p.up); Ecrire(r, "anisotropic_override", p.ani); Ecrire(r, "present_effect", p.eff);
    Ecrire(r, "present_cas_additional_sharpness", p.net); Ecrire(r, "present_dither", p.tr); Ecrire(r, "d3d12_dlss_pre_scene_native", p.om); Ecrire(r, "d3d12_dlss_pre_scene_scale", p.om); Ecrire(r, "texture_cache_memory_limit_soft", p.mem); Ecrire(r, "texture_cache_memory_limit_hard", p.memd);
    Ecrire(r, "render_target_path_d3d12", p.mo); strcpy(e.mo, p.mo); char f[8]; sprintf(f, "%d", k == 1 ? 60 : Palier()); Ecrire(r, "mua_frame_rate", f);
  }
  const bool ancien = Egal(e.jeu, "mua1-gold") || (Egal(e.jeu, "mua1") && g_quatre != 2);  // Ultimate Alliance 1 ou Gold, pas Spider-Man
  Ligne(ui, "Rendering engine", Egal(e.mo, "rtv") && ancien ? "Fast: far more FPS. In this game, DLSS and FSR 3.1 only work with Precise: with Fast they stay off, and edges are smoothed another way. If the picture has a flaw, go back to Precise."
        : Egal(e.mo, "rov") && Radeon() ? "On AMD Radeon cards, Precise can be very slow. If the game drops below 60 FPS, try Fast. If the picture has a flaw, go back to Precise."
        : Egal(e.mo, "rov") ? "Precise is much slower: with DLSS, FSR 3.1 or x2 the game can fall very low. Choose Fast for far more FPS." : "Fast draws the game directly with your graphics card: far more FPS. DLSS and FSR 3.1 now work with it too. If the picture has a flaw, go back to Precise.");
  static const char* const nM[] = {"Precise", "Fast"}; k = Choisir(ui, "patch_moteur", nM, 2, Egal(e.mo, "rtv"));
  if (k >= 0) { Ecrire(r, "render_target_path_d3d12", k ? "rtv" : "rov"); }
  return Liste(ui, a, b, c, d, v);
}

static void TailleFenetre(void* ui, const char* a, const char* b) {
  Reglages* r = *(Reglages**)(*(BYTE**)ui + 0x1e0); char v[16]; g_sansTaille = Lire(r, "fullscreen", v, 16) && !strcmp(v, "true"); if (!g_sansTaille) Ligne(ui, a, b);
}
static bool Choix(void* ui, const char* titre, const char*, const char*, const char*, const Vec*, int) {
  Reglages* r = *(Reglages**)(*(BYTE**)ui + 0x1e0); Etat e; Tout(r, e);
  static const char* const nOO[] = {"Off", "On"}; int c;
  bool natif = Egal(e.q, "native"), sans = Egal(e.aa, "none"), dlss = Egal(e.up, UPD), fsr = Egal(e.up, UP);  // DLSS et FSR 3.1 contiennent deja leur propre TAA
  bool taa = (dlss || fsr) && sans;
  // --- Anti-aliasing, avec TAA
  static const char* const nAA[] = {"Off", "FXAA", "Extreme", "TAA"}; static const char* const cAA[] = {"none", "fxaa", "fxaa_extreme"};
  int sel = taa ? 3 : Egal(e.aa, "fxaa") ? 1 : Egal(e.aa, "fxaa_extreme") ? 2 : 0;
  static int demande;  // 1 : TAA vient d'etre choisi, 2 : le lanceur l'a refuse
  if (demande == 1) demande = taa ? 0 : 2;
  Ligne(ui, titre, demande == 2 ? "TAA isn't available on this graphics card: see the AMD FSR 3.1 line above."
                   : dlss       ? "TAA always comes with NVIDIA DLSS. In this game it costs FPS and can leave a trail behind moving heroes: for the smoothest picture, set Upscaling to Off and take Extreme."
                   : fsr && !natif ? "TAA always comes with AMD FSR 3.1. If the game drops below 60 FPS, set Upscaling to Off and take Extreme."
                                   : "Smooths jagged edges. TAA is the cleanest but costs a lot of FPS in this game. Extreme is softer and keeps 60 FPS steady.");
  bool spid = g_quatre == 2 && (Egal(e.jeu, "mua1") || Egal(e.jeu, "spiderman")); c = Choisir(ui, "patch_aa", nAA, 4, sel);
  if (c == 3) { Ecrire(r, "swap_post_effect", "none"); if (!dlss && !fsr) { Ecrire(r, "mua_upscale_quality", "native"); Ecrire(r, "mua_upscaler", UP); demande = 1; } }
  else if (c >= 0) { demande = 0; Ecrire(r, "swap_post_effect", cAA[c]); if (natif && (fsr || (dlss && c == 0))) Ecrire(r, "mua_upscaler", "off"); }
  // --- Frame generation
  const wchar_t* exe = g_quatre == 2 && (Egal(e.jeu, "mua1") || Egal(e.jeu, "spiderman")) ? L"marvel_ultimate_alliance_spiderman.exe" : Egal(e.jeu, "mua1") ? L"marvel_ultimate_alliance_mua1.exe" : Egal(e.jeu, "mua1-gold") ? L"marvel_ultimate_alliance_mua1_gold.exe" : L"marvel_ultimate_alliance_mua2.exe";
  if (wcscmp(exe, g_exe)) { wcscpy(g_exe, exe); g_fgLu = false; }
  if (g_admin && WaitForSingleObject(g_admin, 0) == WAIT_OBJECT_0) { CloseHandle(g_admin); g_admin = 0; g_fgLu = false; }
  if (!g_fgLu && !g_admin) LireFgVite();
  Ligne(ui, "Frame generation", g_admin ? "Windows is asking for your permission to change the NVIDIA driver..." : g_fgErr == -9999 ? "Unavailable: it needs a GeForce RTX 40 or 50." : g_fgErr == -9998 ? "Unavailable: update the NVIDIA driver (571.86 or newer)."
                                : g_fgErr ? "The NVIDIA driver refused the change."
                                : g_fg && (dlss || fsr) && strcmp(e.mo, "rtv") ? "Careful: with DLSS, FSR 3.1 or TAA this game often drops below 60 FPS, and x2 makes every drop more visible. For a smooth picture, set Rendering engine to Fast above." : "NVIDIA Smooth Motion adds one picture between two game pictures: 60 FPS become 120. GeForce RTX 40 and 50. Applied the next time the game starts.");
  static const char* const nFG[] = {"Off", "x2"}; c = Choisir(ui, "patch_fg", nFG, 2, g_fg);
  if (c >= 0 && !g_admin && g_fgLu && g_fgErr != -9999 && g_fgErr != -9998) ChangerFg(c);
  if (g_fg && !g_fgErr) {  // cadence reguliere : 60 x 2 = 120 images sur un ecran a 120 Hz
    char ca[16]; if (!Lire(r, "patch_cadence", ca, 16)) strcpy(ca, "auto"); bool libre = Egal(ca, "free"); static const char* const nC[] = {"Automatic", "Free"};
    Ligne(ui, "x2 rhythm", "Automatic: the game keeps a rate that fits your screen exactly (90 FPS x2 = 180 Hz with the Fast engine). If the graphics card can't follow, it drops to half instead of stuttering. Your screen always stays at its own rate. Free: no limit, but the picture may look jerky.");
    c = Choisir(ui, "patch_cad", nC, 2, libre); if (c >= 0) { Ecrire(r, "patch_cadence", c ? "free" : "auto"); libre = c; }
    if (!libre && Lire(r, "d3d12_allow_variable_refresh_rate_and_tearing", ca, 16) && Egal(ca, "true")) Ecrire(r, "d3d12_allow_variable_refresh_rate_and_tearing", "false");
  }
  else {  // sans x2 : paliers qui tombent juste
    char ca[16]; if (!Lire(r, "patch_regulier", ca, 16)) strcpy(ca, "auto"); static const char* const nR[] = {"Automatic", "Free"};
    Ligne(ui, "Steady pictures", "Automatic: without G-SYNC, the game picks by itself the highest rate that fits your screen exactly (180, 90 or 60 FPS on 180 Hz). Between two of them, the picture is jerky even if the number is higher. Free: no choice is made.");
    c = Choisir(ui, "patch_reg", nR, 2, Egal(ca, "free")); if (c >= 0) Ecrire(r, "patch_regulier", c ? "free" : "auto");
  }
  // --- Nettete (AMD CAS) : FSR 3.1 et FSR 1 ont la leur
  if (!fsr && !Egal(e.up, "fsr")) {
    double v = atof(e.net); sel = !Egal(e.eff, "cas") ? 0 : v < .25 ? 1 : v < .75 ? 2 : 3; static const char* const nN[] = {"Off", "Light", "Medium", "Strong"}; static const char* const cN[] = {"0", "0", "0.5", "1"};
    Ligne(ui, "Picture sharpness", "Brings out the details with AMD CAS. Costs almost nothing."); c = Choisir(ui, "patch_net", nN, 4, sel);
    if (c >= 0) { Ecrire(r, "present_effect", c ? "cas" : "bilinear"); Ecrire(r, "present_cas_additional_sharpness", cN[c]); }
  }
  if (dlss) {
    static const char* const nM[] = {"Auto", "K", "L", "M"}; static const char* const cM[] = {"0", "11", "12", "13"}; sel = Egal(e.mdl, "11") ? 1 : Egal(e.mdl, "12") ? 2 : Egal(e.mdl, "13") ? 3 : 0;
    Ligne(ui, "DLSS model", "The AI model that rebuilds the picture. Auto lets NVIDIA choose. L and M are newer but heavier."); if ((c = Choisir(ui, "patch_mdl", nM, 4, sel)) >= 0) Ecrire(r, "d3d12_dlss_preset", cM[c]);
  }
  if (dlss || fsr) {
    char st[16]; if (!Lire(r, "patch_stable_lights", st, 16)) strcpy(st, "true");
    Ligne(ui, "Steady lights", "Stops lights and shadows from flickering with DLSS, FSR 3.1 or TAA. Off gives slightly finer edges, but lights may flicker. Applied the next time the game starts.");
    if ((c = Choisir(ui, "patch_lum", nOO, 2, strcmp(st, "false") != 0)) >= 0) Ecrire(r, "patch_stable_lights", c ? "true" : "false");
    static const char* const nS[] = {"Normal", "High"}; Ligne(ui, "Shadow quality", "High draws shadows at full resolution with DLSS or FSR 3.1: sharper, but heavier.");
    if ((c = Choisir(ui, "patch_om", nS, 2, Egal(e.om, "false"))) >= 0) { Ecrire(r, "d3d12_dlss_pre_scene_native", c ? "false" : "true"); Ecrire(r, "d3d12_dlss_pre_scene_scale", c ? "false" : "true"); }
  }
  Ligne(ui, "Smooth gradients", "Removes the visible bands in skies, smoke and shadows."); if ((c = Choisir(ui, "patch_tr", nOO, 2, Egal(e.tr, "true"))) >= 0) Ecrire(r, "present_dither", c ? "true" : "false");
  { static const char* const nT[] = {"Normal", "Large", "Maximum"}; static const char* const cT[][2] = {{"384", "768"}, {"2048", "4096"}, {"4096", "8192"}}; int m = atoi(e.mem); sel = m < 700 ? 0 : m < 3500 ? 1 : 2;
    Ligne(ui, "Texture memory", "Keeps more textures in video memory, for fewer hitches. Large needs 8 GB, Maximum 12 GB or more."); if ((c = Choisir(ui, "patch_mem", nT, 3, sel)) >= 0) { Ecrire(r, "texture_cache_memory_limit_soft", cT[c][0]); Ecrire(r, "texture_cache_memory_limit_hard", cT[c][1]); } }
  { static const char* const nE[] = {"Smooth", "Exact"}; Ligne(ui, "Loading new effects", "Smooth: an effect seen for the first time may appear slightly late. Exact: nothing is missing, but the game may freeze briefly.");
    if ((c = Choisir(ui, "patch_as", nE, 2, Egal(e.as, "false"))) >= 0) Ecrire(r, "async_shader_compilation", c ? "false" : "true"); }
  Ligne(ui, "Black bars", "Off fills the whole screen by stretching the picture very slightly (about 2% on 3440x1440). On keeps the thin black bars.");
  if ((c = Choisir(ui, "patch_bandes", nOO, 2, !Egal(e.ba, "false"))) >= 0) Ecrire(r, "present_letterbox", c ? "true" : "false");
  return false;
}

// ---------------------------------------------------------------- langue du jeu et du lanceur
static HANDLE g_lang; static bool g_langVoulue, g_langRate, g_langChange;
// Gold : le choix de la personne ; sinon celui du premier lancement ; sinon (jeu lance directement par RecompLauncher) la langue de Windows.
static bool GoldFr() { char v[8]; if (Opt("gold_langue", v, 8) || Opt("langue_depart", v, 8)) return strcmp(v, "en") != 0; return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH; }
static bool LireLangue() { wchar_t p[MAX_PATH + 40]; CheminPatch(p, L"langue.txt"); HANDLE h = CreateFileW(p, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return true; char b[8] = {}; DWORD n; ReadFile(h, b, 7, &n, 0); CloseHandle(h); return strncmp(b, "en", 2) != 0; }
static void PrepFini(bool); static void PrepPas();
static void Suivre() {  // une fois par image
  PrepPas();
  if (g_langChange) { g_langChange = false; g_vus.clear(); g_tPage = g_t; }
  if (!g_lang || WaitForSingleObject(g_lang, 0) != WAIT_OBJECT_0) return;
  DWORD code = 1; GetExitCodeProcess(g_lang, &code); CloseHandle(g_lang); g_lang = 0; g_occupe = false; g_langRate = code != 0; g_fr = LireLangue(); PrepFini(code == 0); g_langChange = true; Journal("langue : code %lu, francais %d", code, g_fr);
}
namespace prep { static bool SansJeu(); static bool Noter(bool); }
static void ChangerLangue(bool fr) {
  if (prep::SansJeu() && prep::Noter(fr)) { g_fr = fr; g_langRate = false; g_langChange = true; Journal("langue : %s, jeu pas encore installe", fr ? "francais" : "anglais"); return; }  // rien a traduire pour l'instant : les textes suivront a l'installation du jeu
  wchar_t p[MAX_PATH + 40], sy[MAX_PATH], cmd[1200]; CheminPatch(p, L"patch.ps1"); GetSystemDirectoryW(sy, MAX_PATH);
  swprintf(cmd, 1200, L"\"%ls\\WindowsPowerShell\\v1.0\\powershell.exe\" -NoProfile -ExecutionPolicy Bypass -File \"%ls\" -Action %ls -SansPause -Lanceur", sy, p, fr ? L"francais" : L"anglais");
  STARTUPINFOW si = {}; si.cb = sizeof si; PROCESS_INFORMATION pi = {}; g_langRate = !CreateProcessW(0, cmd, 0, 0, FALSE, CREATE_NO_WINDOW, 0, 0, &si, &pi); Journal("langue demandee : %ls (%d)", fr ? L"francais" : L"anglais", !g_langRate);
  if (g_langRate) return; CloseHandle(pi.hThread); g_lang = pi.hProcess; g_occupe = true; g_langVoulue = fr;
}
#include "prep.inc"
#include "choix.inc"
static void PrepFini(bool ok) { prep::Fini(ok); }
namespace dlc { static void Suite(); } namespace parties { static void Accueillir(); }
namespace spider { static void Suivre(); }
static void PrepPas() { PremiereLangue(); spider::Suivre(); parties::Accueillir(); dlc::Suite(); prep::Pas(); }
static bool PrepAvantJouer() { return prep::AvantJouer(); }
static void PrepVite() { prep::g_vite = true; prep::g_vu = false; }
static bool PrepVu() { return prep::g_vu && !g_occupe; }
#include "son.inc"
static bool (*Bascule)(void*, const char*, const char*, const char*, bool, const char*, const char*);
#include "bruit.h"
static void JouerBruit() {  // PlaySound garde le tableau pendant la lecture : il reste en memoire
  static std::vector<uint8_t> w; static BOOL(WINAPI * f)(const char*, HMODULE, DWORD); if (w.empty()) { w = Bruit(.55f); if (HMODULE m = LoadLibraryW(L"winmm.dll")) f = (BOOL(WINAPI*)(const char*, HMODULE, DWORD))(void*)GetProcAddress(m, "PlaySoundA"); }
  BOOL ok = f && f((const char*)w.data(), 0, 4 | 1 | 2); static int n; if (n++ < 3) Journal("bruit du succes : %d", ok);  // SND_MEMORY, SND_ASYNC, SND_NODEFAULT
}
static bool HautJeu(void* ui, const char* a, const char* b, const char* c, bool d, const char* e, const char* f) {
  Reglages* r = *(Reglages**)(*(BYTE**)ui + 0x1e0); char jeu[32]; Lire(r, "mua_game", jeu, 32);
  if (Egal(jeu, "mua2")) {
    static const char* const n[] = {"English", "Fran\xC3\xA7""ais"};
    Ligne(ui, "Language", g_occupe ? "Changing the game files, please wait a few seconds..." : g_langRate ? "The language could not be changed. Close the game, then open this launcher again. If it still fails, reinstall the game from your ISO." : "Language of the game's texts and of this launcher. The voices stay in English.");
    int k = Choisir(ui, "patch_langue", n, 2, g_occupe ? g_langVoulue : g_fr); if (k >= 0 && !g_occupe) { prep::g_vise_[0] = 0; prep::g_rate = false; ChangerLangue(k == 1); }
  }
  if (Egal(jeu, "mua1-gold")) {
    static const char* const n[] = {"English", "Fran\xC3\xA7""ais"}; bool fr = GoldFr();
    Ligne(ui, "Language", "Language of the game's texts. The voices stay in English. Applied the next time the game starts.");
    int k = Choisir(ui, "gold_langue", n, 2, fr); if (k >= 0) OptMettre("gold_langue", k ? "fr" : "en");
  }
  if (g_quatre == 2 && (Egal(jeu, "mua1") || Egal(jeu, "spiderman"))) {
    static const char* const n[] = {"English", "Fran\xC3\xA7""ais"}; const char* v = OptCase("spider_langue"); bool fr = !v || strcmp(v, "en");
    Ligne(ui, "Language", "Language of the game, voices included. Applied the next time the game starts.");
    int k = Choisir(ui, "spider_langue", n, 2, fr); if (k >= 0) OptMettre("spider_langue", k ? "fr" : "en");
  }
  SonLignes(ui);
  { char bs[16]; bool oui = !(Lire(r, "patch_son_succes", bs, 16) && Egal(bs, "false")); static const char* const n[] = {"Off", "On"}; Ligne(ui, "Achievement sound", "A short sound when you unlock an achievement in game. To hear it now: Off, then On.");
    int k = Choisir(ui, "patch_bs", n, 2, oui); if (k >= 0) { Ecrire(r, "patch_son_succes", k ? "true" : "false"); if (k) JouerBruit(); } }
  { char pe[16]; bool oui = !(Lire(r, "patch_plein_ecran", pe, 16) && Egal(pe, "false")); static const char* const n[] = {"Off", "On"}; Ligne(ui, "Launcher in full screen", "Opens this launcher in full screen every time. F11 switches at any moment. Applied the next time it opens.");
    int k = Choisir(ui, "patch_pe", n, 2, oui); if (k >= 0) Ecrire(r, "patch_plein_ecran", k ? "true" : "false"); }
  { char f1[16]; bool oui = !(Lire(r, "patch_f12", f1, 16) && Egal(f1, "false")); static const char* const n[] = {"Off", "On"}; Ligne(ui, "F12 closes the game", "Press F12 twice in game to close it. This launcher then comes back by itself, as with Alt+F4 or the game's own menu.");
    int k = Choisir(ui, "patch_f12", n, 2, oui); if (k >= 0) Ecrire(r, "patch_f12", k ? "true" : "false"); }
  return Bascule(ui, a, b, c, d, e, f);
}

static bool Poser(BYTE* p, const BYTE* v, size_t n) {
  DWORD o; if (!VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &o)) return false;
  memcpy(p, v, n); VirtualProtect(p, n, o, &o); FlushInstructionCache(GetCurrentProcess(), p, n); return true;
}
static BYTE* Proche(BYTE* b) {
  for (SIZE_T d = 0x1000000; d < 0x70000000; d += 0x100000) if (void* p = VirtualAlloc(b + d, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) return (BYTE*)p;
  return 0;
}
static bool Detourner(DWORD rva, const char* octets, void* f) {  // remplace un « call » par un appel a f
  static BYTE* s; static int n; BYTE* p = g_base + rva; if (memcmp(p, octets, 6)) return false; if (!s && !(s = Proche(g_base))) return false;
  BYTE* q = s + 16 * n++; BYTE j[14] = {0xff, 0x25, 0, 0, 0, 0}; memcpy(j + 6, &f, 8); memcpy(q, j, 14);
  int32_t rel = (int32_t)(q - (p + 5)); BYTE v[5] = {0xe8}; memcpy(v + 1, &rel, 4); return Poser(p, v, 5);
}
// La liste des cadences du recompilateur (30, 60, 90, 120, 144, 165, 240) n'a pas 180 : on remplace 165, dans le lanceur comme dans le jeu.
static void Cadences(DWORD rva, bool jeu = false) { static const int av[8] = {30, 60, 90, 120, 144, 165, 240, 0}; const int n = 180; int* q = (int*)(g_base + rva); if (memcmp(q, av, sizeof av)) { Journal("cadence 180 : version inconnue"); return; } Poser((BYTE*)(q + 5), (const BYTE*)&n, 4); const int m = 45; if (jeu) Poser((BYTE*)(q + 6), (const BYTE*)&m, 4); }
// Ecrit « cle = valeur » dans un fichier de reglages, avant que le programme ne le lise.
static bool Regler(const wchar_t* f, const char* k, const char* voulu) {
  wchar_t p[MAX_PATH + 60], t[MAX_PATH + 60]; GetModuleFileNameW(g_moi, p, MAX_PATH); wcscpy(wcsrchr(p, L'\\') + 1, f); wcscpy(t, p); wcscat(t, L".tmp");
  HANDLE h = CreateFileW(p, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE && GetLastError() != ERROR_ACCESS_DENIED && GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) { wchar_t d[MAX_PATH + 60]; wcscpy(d, p); *wcsrchr(d, L'\\') = 0; CreateDirectoryW(d, 0); h = CreateFileW(p, GENERIC_READ | GENERIC_WRITE, 7, 0, CREATE_NEW, 0, 0); }  // tout premier lancement : pas encore de fichier
  if (h == INVALID_HANDLE_VALUE) return false; DWORD n = GetFileSize(h, 0), l = 0; if (n > 1000000) { CloseHandle(h); return false; }
  std::string s(n, 0); bool ok = ReadFile(h, &s[0], n, &l, 0) && l == n; CloseHandle(h); if (!ok) return false;
  size_t i = 0, lk = strlen(k); while ((i = s.find(k, i)) != s.npos && ((i && s[i - 1] != '\n') || (i + lk < s.size() && s[i + lk] != ' ' && s[i + lk] != '='))) ++i;
  std::string ligne = std::string(k) + " = " + voulu; if (i != s.npos) { size_t f2 = s.find_first_of("\r\n", i); s.replace(i, (f2 == s.npos ? s.size() : f2) - i, ligne); }
  else { size_t d = 0; while (d < s.size() && s[d] == '#') { size_t f2 = s.find('\n', d); d = f2 == s.npos ? s.size() : f2 + 1; } if (d && s[d - 1] != '\n') s.insert(d++, "\n"); s.insert(d, ligne + "\n"); }
  h = CreateFileW(t, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return false; ok = WriteFile(h, s.data(), (DWORD)s.size(), &l, 0) && l == s.size(); CloseHandle(h);
  ok = ok && MoveFileExW(t, p, MOVEFILE_REPLACE_EXISTING); if (!ok) DeleteFileW(t); return ok;
}
static const wchar_t *const kComm = L"user_data\\settings.toml", *const kMua2 = L"user_data\\mua2\\game_settings.toml";
static void PleinEcran() {  // reglage du lanceur (F11), pose avant qu'il ne le lise
  char v[16], a[16]; const char* voulu = Opt("patch_plein_ecran", v, 16) && !strcmp(v, "false") ? "false" : "true"; if (Reglage(kComm, "mua_launcher_fullscreen", a, 16) && !strcmp(a, voulu)) return;
  Journal("lanceur : plein ecran %s (%d)", voulu, Regler(kComm, "mua_launcher_fullscreen", voulu));
}
// Premier lancement sur un ecran ultrawide : format de l'ecran et pas de bandes noires. Un choix deja fait n'est jamais change.
static void Format() {
  char v[16]; if (Opt("patch_format_pose", v, 16)) return; OptMettre("patch_format_pose", "1"); if (Reglage(kMua2, "mua_aspect_ratio", v, 16) || Reglage(kComm, "mua_aspect_ratio", v, 16)) return;
  if (!Reglage(kComm, "fullscreen", v, 16)) Regler(kComm, "fullscreen", "true");  // sinon le jeu s'ouvre dans une fenetre de 853 x 480
  DEVMODEW d = {}; d.dmSize = sizeof d; if (!EnumDisplaySettingsW(0, ENUM_CURRENT_SETTINGS, &d) || !d.dmPelsHeight) return; float r = (float)d.dmPelsWidth / d.dmPelsHeight; const char* f = r > 3.3f && r < 3.8f ? "\"32:9\"" : r > 2.2f && r < 2.5f ? "\"21:9\"" : 0; if (!f) return;
  bool a = Regler(kComm, "mua_aspect_ratio", f), b = Reglage(kComm, "present_letterbox", v, 16) || Regler(kComm, "present_letterbox", "false"); Journal("lanceur : ecran %lux%lu, format %s (%d %d)", d.dmPelsWidth, d.dmPelsHeight, f, a, b);
}
// La 0.8.6 avait coupe le DLSS d'office en passant au moteur rapide : on le remet comme avant, une seule fois. Plus aucun reglage n'est change tout seul ensuite.
static void Rendre() {
  char v[16], m[16], u[32]; if (Opt("patch_dlss_rendu", v, 16)) return; OptMettre("patch_dlss_rendu", "1"); if (!Opt("patch_ultra_pose", v, 16)) return;
  if (!Reglage(kComm, "render_target_path_d3d12", m, 16) || strcmp(m, "rtv") || !Reglage(kMua2, "mua_upscaler", u, 32) || strcmp(u, "off")) return;
  bool ok = Regler(kComm, "swap_post_effect", "\"none\"") & Regler(kMua2, "mua_upscaler", "\"dlss\"") & Regler(kMua2, "mua_upscale_quality", "\"quality\""); Journal("lanceur : DLSS Qualite remis comme avant (%d)", ok);
}
// Memoire des textures : 384 Mo d'office, c'est peu pour une carte recente, et le jeu recharge alors souvent les memes. « Grande » si une carte du PC a 8 Go ou plus et que la personne n'a jamais choisi.
static float Vram() {  // memoire de la plus grosse carte presente, en Go (0 si inconnue)
  float mx = 0; DISPLAY_DEVICEW d; d.cb = sizeof d; for (DWORD i = 0; EnumDisplayDevicesW(0, i, &d, 0); ++i) for (int j = 0; j < 12; ++j) {
    wchar_t k[140], nm[256]; swprintf(k, 140, L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\%04d", j); DWORD n = sizeof nm; ULONGLONG v = 0;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, k, L"DriverDesc", RRF_RT_REG_SZ, 0, nm, &n) || wcscmp(nm, d.DeviceString)) continue; n = sizeof v; if (!RegGetValueW(HKEY_LOCAL_MACHINE, k, L"HardwareInformation.qwMemorySize", RRF_RT_ANY, 0, &v, &n) && v / 1073741824.f > mx) mx = v / 1073741824.f; }
  return mx;
}
static void MemoireTextures() {
  char v[16]; if (Reglage(kComm, "texture_cache_memory_limit_soft", v, 16) || Reglage(kComm, "texture_cache_memory_limit_hard", v, 16)) return; const float g = Vram(); if (g < 7.5f) return;
  const bool a = Regler(kComm, "texture_cache_memory_limit_soft", "2048"), b = Regler(kComm, "texture_cache_memory_limit_hard", "4096"); Journal("lanceur : carte de %.0f Go, memoire des textures grande (%d %d)", g, a, b);
}
// Le lanceur cache DLSS et FSR 3.1 quand le moteur rapide est choisi. On lui repond toujours « precis » : ils restent la, et marchent avec les deux moteurs (pont.inc).
static Txt* (*g_lireDrapeau)(Txt*, Vue*);
static Txt* LireDrapeau(Txt* o, Vue* n) { static const char k[] = "render_target_path_d3d12"; if (n && n->n == sizeof k - 1 && !memcmp(n->p, k, n->n)) { static bool dit; if (!dit) { dit = true; Journal("lanceur : DLSS et FSR 3.1 toujours proposes"); } *o = T("rov"); return o; } return g_lireDrapeau(o, n); }
static void Proposer() { void** t = (void**)(g_base + 0x3b04f0); void* v = (void*)GetProcAddress(GetModuleHandleW(L"rexruntime.dll"), "?GetFlagByName@cvar@rex@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V?$basic_string_view@DU?$char_traits@D@std@@@4@@Z"); if (!v || *t != v) { Journal("lanceur : choix DLSS inchange"); return; } g_lireDrapeau = (decltype(g_lireDrapeau))v; void* f = (void*)&LireDrapeau; Poser((BYTE*)t, (BYTE*)&f, 8); }
static bool Garder() {  // dans le jeu : rend vrai si le moteur rapide peut servir
  char v[16]; int n = Opt("patch_essai", v, 16) ? atoi(v) : 0; if (n >= 2) { OptMettre("patch_essai", "0"); Journal("jeu : deux departs rates avec le moteur rapide, retour au precis (%d)", Regler(kComm, "render_target_path_d3d12", "\"rov\"")); return false; }
  sprintf(v, "%d", n + 1); OptMettre("patch_essai", v); return true;
}
// En plein ecran, l'interface du lanceur grandit avec l'ecran (environ 960 points de haut) au lieu de rester minuscule ; en fenetre, rien ne change.
static unsigned (*g_dpi)(void*); static HWND g_fenL;
static BOOL CALLBACK FenetreL(HWND h, LPARAM) { DWORD p; RECT r; if (GetWindowThreadProcessId(h, &p), p != GetCurrentProcessId() || !IsWindowVisible(h) || !GetClientRect(h, &r) || r.right < 600) return TRUE; g_fenL = h; return FALSE; }
static unsigned Dpi(void* w) {
  unsigned d = g_dpi(w); if (!g_fenL || !IsWindow(g_fenL)) { g_fenL = 0; EnumThreadWindows(GetCurrentThreadId(), FenetreL, 0); if (!g_fenL) return d; }
  RECT r; MONITORINFO m; m.cbSize = sizeof m; if (!GetWindowRect(g_fenL, &r) || !GetMonitorInfoW(MonitorFromWindow(g_fenL, MONITOR_DEFAULTTONEAREST), &m) || memcmp(&r, &m.rcMonitor, sizeof r)) return d;
  float v = (r.bottom - r.top) / 10.f, l = (r.right - r.left) * 96 / 1280.f; if (v > l) v = l; if (v > 288) v = 288; return v > d ? (unsigned)(v + .5f) : d;  // 960 points = 96 dpi x H / 960
}
static void Agrandir() {
  static const BYTE av[] = {0x48, 0x83, 0xec, 0x28, 0x48, 0x8b, 0x89, 0xc8, 0, 0, 0, 0x48, 0x85, 0xc9, 0x74, 0x17}; BYTE* f = (BYTE*)(void*)GetProcAddress(GetModuleHandleW(L"rexruntime.dll"), "?GetLatestDpiImpl@WindowSDL@ui@rex@@MEBAIXZ");
  if (!f || memcmp(f, av, sizeof av)) { Journal("lanceur : taille de l'interface inchangee"); return; }
  BYTE* t = (BYTE*)VirtualAlloc(0, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE); if (!t) return; BYTE j[14] = {0xff, 0x25, 0, 0, 0, 0}; memcpy(t, f, 14); BYTE* suite = f + 14; memcpy(j + 6, &suite, 8); memcpy(t + 14, j, 14); g_dpi = (unsigned (*)(void*))(void*)t;
  void* moi = (void*)&Dpi; memcpy(j + 6, &moi, 8); if (!Poser(f, j, 14)) return;
  DEVMODEW d = {}; d.dmSize = sizeof d; if (EnumDisplaySettingsW(0, ENUM_CURRENT_SETTINGS, &d)) { g_nettete = d.dmPelsHeight / 960.f; if (g_nettete < 1) g_nettete = 1; if (g_nettete > 3) g_nettete = 3; }
  Journal("lanceur : interface agrandie en plein ecran (x%.2f)", g_nettete);
}
// La page Graphismes se figeait 1 a 2 s la premiere fois : le lanceur y demande a NVIDIA si le DLSS est possible, et le patch lit le pilote.
// Les deux se font maintenant a l'ouverture du lanceur, a part ; la page n'a plus qu'a lire la reponse.
namespace pre {
struct Rep { int ok; unsigned pb, arch; char os[64]; }; struct Api { unsigned v; int (*demander)(void*, const wchar_t*, Rep*); void* reste[7]; };
static HANDLE fil; static Rep rep; static LUID carte; static int code = -1; static Api api; static const Api* vrai;
static int Demander(void* a, const wchar_t* d, Rep* r) {
  if (fil) WaitForSingleObject(fil, INFINITE); DXGI_ADAPTER_DESC x; if (code >= 0 && a && SUCCEEDED(((IDXGIAdapter*)a)->GetDesc(&x)) && !memcmp(&x.AdapterLuid, &carte, sizeof carte)) { *r = rep; return code; }
  return vrai->demander(a, d, r);
}
static const Api* Donner(unsigned v) { static auto g = (const Api* (*)(unsigned))(void*)GetProcAddress(GetModuleHandleW(L"mua_dlss_bridge.dll"), "RexDlssBridgeGetApi"); vrai = g ? g(v) : 0; if (!vrai) return 0; api = *vrai; api.demander = &Demander; return &api; }
static FARPROC WINAPI Adresse(HMODULE m, LPCSTR n) { FARPROC f = GetProcAddress(m, n); return f && (ULONG_PTR)n > 0xffff && !strcmp(n, "RexDlssBridgeGetApi") ? (FARPROC)(void*)&Donner : f; }
static DWORD WINAPI Fil(void*) {
  double t0 = GetTickCount(); wchar_t p[MAX_PATH + 60], d[MAX_PATH + 60]; GetModuleFileNameW(g_moi, p, MAX_PATH); wchar_t* s = wcsrchr(p, L'\\') + 1; wcscpy(s, L"user_data\\cache\\mua2\\ngx"); wcscpy(d, p); for (wchar_t* q = wcsstr(d, L"user_data"); (q = wcschr(q + 1, L'\\'));) { *q = 0; CreateDirectoryW(d, 0); *q = L'\\'; } CreateDirectoryW(d, 0);
  wcscpy(s, L"mua_dlss_bridge.dll"); HMODULE m = LoadLibraryExW(p, 0, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS); auto g = m ? (const Api* (*)(unsigned))(void*)GetProcAddress(m, "RexDlssBridgeGetApi") : 0; const Api* a = g ? g(1) : 0;
  auto cf = (HRESULT(WINAPI*)(REFIID, void**))(void*)GetProcAddress(LoadLibraryW(L"dxgi.dll"), "CreateDXGIFactory1"); IDXGIFactory1* f = 0; static const GUID iid = {0x770aae78, 0xf26f, 0x4dba, {0xa8, 0x29, 0x25, 0x3c, 0x83, 0xd1, 0xb3, 0x87}};
  if (a && cf && SUCCEEDED(cf(iid, (void**)&f))) { IDXGIAdapter1* x; for (UINT i = 0; code < 0 && SUCCEEDED(f->EnumAdapters1(i, &x)); ++i) { DXGI_ADAPTER_DESC k; if (SUCCEEDED(x->GetDesc(&k)) && k.VendorId == 0x10de) { carte = k.AdapterLuid; int c = a->demander(x, d, &rep); if (!c) code = c; else break; } x->Release(); } f->Release(); }
  Journal("lanceur : DLSS verifie d'avance (%s) en %.0f ms", code ? "sans reponse" : rep.ok ? "possible" : "impossible", GetTickCount() - t0); return 0;
}
static HANDLE filFg; static wchar_t exeFg[64]; static int fg, fgErr;
static DWORD WINAPI Pilote(void*) { char j[32]; if (!Reglage(L"user_data\\settings.toml", "mua_game", j, 32)) strcpy(j, "mua2"); wcscpy(exeFg, !strcmp(j, "mua1") ? L"marvel_ultimate_alliance_mua1.exe" : !strcmp(j, "mua1-gold") ? L"marvel_ultimate_alliance_mua1_gold.exe" : L"marvel_ultimate_alliance_mua2.exe"); DWORD t = GetTickCount(); fgErr = nv::Aller(exeFg, 0, &fg); Journal("lanceur : pilote NVIDIA lu d'avance en %lu ms", GetTickCount() - t); return 0; }
static void Lancer() { void* f = (void*)&Adresse; Poser(g_base + 0x3b0b60, (BYTE*)&f, 8); fil = CreateThread(0, 0, Fil, 0, 0, 0); filFg = CreateThread(0, 0, Pilote, 0, 0, 0); }
}  // namespace pre
static void LireFgVite() {  // rien d'attendu ici : tant que le pilote n'a pas repondu, l'ancien etat reste affiche
  if (pre::filFg) { if (WaitForSingleObject(pre::filFg, 0) != WAIT_OBJECT_0) return; CloseHandle(pre::filFg); pre::filFg = 0; if (!wcscmp(g_exe, pre::exeFg)) { g_fg = pre::fg; g_fgErr = pre::fgErr; g_fgLu = true; return; } }
  LireFg();
}
struct Fonc; static void DessinPage(Fonc*, void*);
static void Lanceur() {
  if (memcmp(g_base + 0x384f5c, "Anti-aliasing", 14) || memcmp(g_base + 0x390a95, "Smooths jagged edges", 20)) { Journal("lanceur : version inconnue, aucune option ajoutee"); return; }
  Ligne = (decltype(Ligne))(g_base + 0x13460); Boutons = (decltype(Boutons))(g_base + 0x13620); Liste = (decltype(Liste))(g_base + 0x13e40); Bascule = (decltype(Bascule))(g_base + 0x14340);
  PleinEcran(); Format(); Rendre(); MemoireTextures(); Proposer(); Agrandir(); Cadences(0x3728a0); if (memcmp(g_base + 0x36f9d0, "mua_dlss_bridge.dll", 20)) Journal("lanceur : version inconnue, pas de verification d'avance"); else pre::Lancer();
  if (Detourner(0x199ca, "\x48\x8b\x01\xff\x50\x10", (void*)&DessinPage)) { const BYTE nop = 0x90; Poser(g_base + 0x199cf, &nop, 1); } else g_sansSpecs = true;
  bool a = Detourner(0x27bfcc, "\xe8\x9f\x79\xd9\xff\x90", (void*)&Choix), b = Detourner(0x277e79, "\xe8\xc2\xbf\xd9\xff\x90", (void*)&HautGraphismes), c = Detourner(0x281d34, "\xe8\x07\x26\xd9\xff\x0f", (void*)&HautJeu); if (!Detourner(0x274840, "\xe8\x1b\xec\xd9\xff\x49", (void*)&TailleFenetre)) Journal("lanceur : taille de fenetre toujours affichee");
  Journal("lanceur : options graphiques %d, profils %d, langue %d", a, b, c);
}
// Lumieres stables : le DLSS / FSR 3.1 decale chaque image d'une fraction de pixel ; ce jeu calcule ses lumieres sur cette image, qui tremblent alors.
// On fige ce decalage (compteur jitter_index_ du module graphique, charge apres le programme).
// Accrocs : quand un effet apparait pour la premiere fois, sa preparation prend jusqu'a 1 s. Elle se fait a part et l'effet est saute en attendant,
// mais la fin de chaque image attendait quand meme toutes les preparations (PipelineCache::EndSubmission) : le jeu se figeait. On retire cette attente.
enum { kLumieres = 1, kAccrocs = 2, kSeul = 4 };  // kSeul : rien d'autre que les accrocs
#include "pont.inc"
static bool g_pont;
static void File(HMODULE m);
static DWORD WINAPI Module(void* quoi) {
  HMODULE m = 0; for (int i = 0; i < 20000 && !(m = GetModuleHandleW(L"rexgpu-xenos.dll")); ++i) Sleep(3); if (!m) { Journal("jeu : module graphique absent"); return 0; }
  auto nt = (IMAGE_NT_HEADERS*)((BYTE*)m + ((IMAGE_DOS_HEADER*)m)->e_lfanew); bool taille = nt->OptionalHeader.SizeOfImage > 0x17e120;
  if ((intptr_t)quoi & kLumieres) {
    static const BYTE av[] = {0x49, 0xff, 0x85, 0xc0, 0, 0, 0}, non[] = {0x0f, 0x1f, 0x80, 0, 0, 0, 0}; BYTE* q = (BYTE*)m + 0x15d0c2;
    if (!taille || memcmp(q, av, 7)) Journal("jeu : module graphique inconnu, lumieres non stabilisees"); else Journal("jeu : lumieres stables %s", Poser(q, non, 7) ? "actives" : "refusees");
  }
  if (g_pont) pont::Finir(m);
  if (!((intptr_t)quoi & kSeul)) File(m);
  if ((intptr_t)quoi & kAccrocs) {
    static const BYTE av[] = {0x48, 0x8b, 0x86, 0xb8, 4, 0, 0, 0x48, 0x3b, 0x86, 0xc0, 4, 0, 0, 0x0f, 0x84, 6, 1, 0, 0, 0x48, 0x89, 0xf1, 0xe8, 0xc3, 0xfd, 0xff, 0xff}, ap[] = {0x90, 0xe9}; BYTE* q = (BYTE*)m + 0x17dfc1;
    if (!taille || memcmp(q, av, sizeof av)) Journal("jeu : module graphique inconnu, accrocs non corriges"); else {
      Journal("jeu : attente des nouveaux effets %s", Poser(q + 14, ap, 2) ? "retiree" : "refusee");
      // Tant qu'un effet se fabriquait (300 ms), rien n'etait envoye a la carte : le jeu, qui attend une reponse de la carte, se figeait autant. Les effets pas prets sont deja sautes, donc on envoie quand meme.
      static const struct { DWORD a; BYTE v[9]; } env[] = {{0xfea63, {0x48, 0x3b, 0x83, 0xc0, 4, 0, 0, 0x74, 0x4e}}, {0xff482, {0x49, 0x3b, 0x86, 0xc0, 4, 0, 0, 0x74, 0x4f}}, {0xff549, {0x48, 0x3b, 0x83, 0xc0, 4, 0, 0, 0x74, 0x4e}}, {0x100020, {0x48, 0x3b, 0x86, 0xc0, 4, 0, 0, 0x74, 0x54}}};
      int bon = 0, mis = 0; const BYTE saut = 0xeb; for (auto& e : env) bon += !memcmp((BYTE*)m + e.a, e.v, 9); if (bon == 4) for (auto& e : env) mis += Poser((BYTE*)m + e.a + 7, &saut, 1);
      Journal("jeu : freezes des nouveaux effets %s (%d)", mis == 4 ? "retires" : "inchanges", mis);
    }
  }
  return 0;
}
// Generation d'images x2 : les images ne sont regulieres que si l'ecran en montre un nombre exact. 60 x 2 = 120 sur 180 Hz : une image reste 1 rafraichissement,
// la suivante 2 ; sans limite, il en arrive trop et Windows en jette. Donc jeu a 60 et ecran a 120 Hz, le temps de la partie (Windows remet l'ecran tout seul a la fin).
static int G_Mesurer();
static BOOL CALLBACK Fenetre(HWND h, LPARAM l);
// Titre de la fenetre du lanceur (barre des taches).
static void Icone(HWND w) { for (int g = 0; g < 2; ++g) if (HANDLE i = LoadImageW(g_moi, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(g ? SM_CXICON : SM_CXSMICON), GetSystemMetrics(g ? SM_CYICON : SM_CYSMICON), 0)) SendMessageTimeoutW(w, WM_SETICON, g, (LPARAM)i, SMTO_ABORTIFHUNG, 2000, 0); }
static DWORD WINAPI Titre(void*) { HWND w = 0; for (int i = 0; i < 1200 && !w; ++i) { Sleep(50); EnumWindows(Fenetre, (LPARAM)&w); } if (w) Icone(w); for (int i = 0; w && i < 5; ++i) { SetWindowTextW(w, L"MARVEL ALLIES"); Sleep(700); } return 0; }
static DWORD WINAPI Gsync(void*) { HWND w = 0; for (int i = 0; i < 1200 && !w; ++i) { Sleep(50); EnumWindows(Fenetre, (LPARAM)&w); } if (!w) return 0; Icone(w); Sleep(15000); MONITORINFOEXW mi; mi.cbSize = sizeof mi; if (GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi)) { int v = nv::Vrr(mi.szDevice); if (v < 0) Journal("jeu : G-SYNC inconnu"); else Journal("jeu : G-SYNC active %d, possible %d, demande %d, en cours %d", v & 1, v >> 1 & 1, v >> 2 & 1, v >> 4 & 1); } return 0; }
static BOOL CALLBACK Fenetre(HWND h, LPARAM l) { DWORD p; GetWindowThreadProcessId(h, &p); RECT r; if (p != GetCurrentProcessId() || !IsWindowVisible(h) || !GetClientRect(h, &r) || r.right < 600) return TRUE; *(HWND*)l = h; return FALSE; }
static volatile int g_x2n, g_x2hz;  // limite posee avec le x2, ecran
static bool Limite(int);
static bool Juste(int hz, int i) { return i && hz >= i - 1 && ((hz + 1) % i) <= 1; }
// La plus haute limite d'images qui, doublee, tombe juste sur l'ecran : 90 puis 45 a 180 Hz, 60 puis 30 a 120 Hz. L'ecran, lui, n'est jamais touche.
static int Rythme(int hz, int maxi) { for (int c : {90, 60, 45, 30}) if (c <= maxi && Juste(hz, 2 * c)) return c; return 0; }
static DWORD WINAPI Cadence(void*) {
  int x2 = 0, err = nv::Aller(L"marvel_ultimate_alliance_mua2.exe", 0, &x2); if (err || !x2) { Journal("jeu : generation d'images coupee (%d)", err); return 0; }
  char c[16] = "auto", f[16] = "60"; if (!Opt("patch_cadence", c, 16)) strcpy(c, "auto"); if (!strcmp(c, "free")) { Journal("jeu : x2, cadence libre"); return 0; }
  HWND w = 0; for (int i = 0; i < 1200 && !w; ++i) { Sleep(50); EnumWindows(Fenetre, (LPARAM)&w); } if (!w) { Journal("jeu : x2, fenetre introuvable"); return 0; }
  Sleep(400); MONITORINFOEXW mi; mi.cbSize = sizeof mi; DEVMODEW d = {}; d.dmSize = sizeof d; if (!GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST), &mi) || !EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &d)) return 0;
  if (!Reglage(L"user_data\\mua2\\game_settings.toml", "mua_frame_rate", f, 16)) Reglage(L"user_data\\settings.toml", "mua_frame_rate", f, 16);
  int n = atoi(f), hz = d.dmDisplayFrequency; char mo[16] = "rov"; Reglage(L"user_data\\settings.toml", "render_target_path_d3d12", mo, 16);
  int voulu = n; bool vite = !strcmp(mo, "rtv"); if (n <= 0 || n > 60) voulu = vite ? 90 : 60; if (int c = Rythme(hz, voulu)) voulu = c; else if (voulu > 60) voulu = 60;
  if (voulu != n) Journal("jeu : x2, limite de %d images (%d a l'ecran, %d Hz) %s", voulu, 2 * voulu, hz, Limite(voulu) ? "posee" : "refusee"); else Journal("jeu : x2, %d images (%d a l'ecran, %d Hz)", n, 2 * n, hz);
  g_x2n = voulu; g_x2hz = hz; return 0;
}
#include "dur.h"
// Phrases ecrites en dur dans le programme Xbox (« Saving... », statistiques, options pour quitter...) : remplacees dans la memoire du jeu
// juste apres son chargement, avant qu'il demarre. Celles qui sont trop longues vont dans une zone de documentation interne jamais lue.
static bool Lisible(const void* p, size_t n) { MEMORY_BASIC_INFORMATION m; if (!VirtualQuery(p, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !m.Protect) return false; return (BYTE*)p + n <= (BYTE*)m.BaseAddress + m.RegionSize || Lisible((BYTE*)m.BaseAddress + m.RegionSize, (BYTE*)p + n - ((BYTE*)m.BaseAddress + m.RegionSize)); }
// Le jeu peut reverrouiller la meme zone au meme instant : WriteProcessMemory echoue alors proprement (une copie directe plantait), et on recommence.
static bool Ecrit(BYTE* p, const void* v, size_t n) {
  for (int i = 0; i < 200; ++i) { DWORD o; SIZE_T f = 0; if (VirtualProtect(p, n, PAGE_READWRITE, &o)) { bool ok = WriteProcessMemory(GetCurrentProcess(), p, v, n, &f) && f == n; VirtualProtect(p, n, o, &o); if (ok) return true; } Sleep(1); }
  return false;
}
static DWORD WINAPI Textes(void*) {
  auto pret = [](BYTE* b) {
    if (!Lisible(b + kZone, kZoneN) || memcmp(b + kZone, kZoneAvant, 32)) return false;
    for (auto& d : kDur) { if (!Lisible(b + d.a, d.n) || memcmp(b + d.a, d.en, d.n)) return false; for (unsigned x : d.p) if (x) { if (!Lisible(b + x, 4)) return false; unsigned v; memcpy(&v, b + x, 4); if (__builtin_bswap32(v) != d.a) return false; } }
    return true;
  };
  BYTE* b = 0; for (int i = 0; i < 60000 && !b; ++i) { for (int n = 32; n < 46; ++n) if (Lisible((BYTE*)(1ull << n) + kZone, 32) && pret((BYTE*)(1ull << n))) { b = (BYTE*)(1ull << n); break; } if (!b) Sleep(1); }
  if (!b) { Journal("jeu : textes internes introuvables, laisses en anglais"); return 0; }
  for (auto& d : kDur) for (unsigned x : d.h) if (x) { unsigned v; memcpy(&v, g_base + x, 4); if (v != d.a) { Journal("jeu : programme inconnu, textes internes laisses en anglais"); return 0; } }
  int n = 0; if (!Ecrit(b + kZone, kZoneTxt, kZoneN)) { Journal("jeu : memoire protegee, textes internes laisses en anglais"); return 0; }
  for (auto& d : kDur) {
    bool ok = true; if (d.ici) ok = Ecrit(b + d.a, d.ici, d.nici);
    for (unsigned x : d.h) if (x) ok = Poser(g_base + x, (const BYTE*)&d.neuf, 4) && ok; for (unsigned x : d.p) if (x) { unsigned v = __builtin_bswap32(d.neuf); ok = Ecrit(b + x, &v, 4) && ok; }
    n += ok;
  }
  Journal("jeu : %d phrases internes traduites", n); return 0;
}
// Menus du jeu en 21:9 : les images suivent la largeur de l'ecran (896), mais les textes sont places sur une largeur figee a 682 (16:9), donc trop loin du centre.
// Ce nombre n'est lu que la, a chaque image : le remplacer remet tous les textes des menus sur leurs boutons.
static DWORD WINAPI Largeur(void* v) {
  static const BYTE avant[] = {0x44,0x2a,0x80,0x00,0x44,0x99,0xf5,0xc3,0x44,0x2d,0x34,0x7b};
  const unsigned a = 0x820c153c; float l = 384.f * (int)(intptr_t)v / 9000.f; unsigned u; memcpy(&u, &l, 4); u = __builtin_bswap32(u); BYTE* b = 0;
  for (int i = 0; i < 60000 && !b; ++i) { for (int n = 32; n < 46; ++n) { BYTE* q = (BYTE*)(1ull << n); if (Lisible(q + a, sizeof avant) && !memcmp(q + a, avant, sizeof avant)) { b = q; break; } } if (!b) Sleep(1); }
  if (!b) { Journal("jeu : largeur des textes des menus introuvable"); return 0; }
  bool ok = Ecrit(b + a, &u, 4); for (int i = 0; i < 100 && ok; ++i) { Sleep(100); if (Lisible(b + a, 4) && memcmp(b + a, &u, 4)) ok = Ecrit(b + a, &u, 4); }
  Journal("jeu : textes des menus places pour %d de large %s", (int)l, ok ? "" : "(refuse)"); return 0;
}
// DLC : la liste des portraits du jeu ne connait que « BlackPanther » et « Cable », mais les heros du DLC s'appellent « BlackPantherHero » et « CableHero ». Sans ca, le portrait du heros d'avant reste affiche.
static DWORD WINAPI PortraitsDlc(void*) {
  static const char avant[] = "Cable\0\0\0BlackPanther\0\0\0\0textures\\anark", nom[] = "BlackPantherHero\0CableHero", vieux[] = "Unknown command - This mopp"; const unsigned a = 0x820c12b4, t = 0x82b3a6e8, l = 0x820cdaa8; const BYTE lu[] = {0x82, 0x0c, 0x12, 0xbc, 0x82, 0x0c, 0x12, 0xb4}, neuf[] = {0x82, 0x0c, 0xda, 0xa8, 0x82, 0x0c, 0xda, 0xb9}; BYTE* b = 0;
  for (int i = 0; i < 60000 && !b; ++i) { for (int n = 32; n < 46; ++n) { BYTE* q = (BYTE*)(1ull << n); if (Lisible(q + a, sizeof avant) && !memcmp(q + a, avant, sizeof avant - 1) && Lisible(q + t, 8) && !memcmp(q + t, lu, 8) && !memcmp(q + l, vieux, sizeof vieux - 1)) { b = q; break; } } if (!b) Sleep(1); }
  if (!b) { Journal("jeu : liste des portraits introuvable"); return 0; }
  bool ok = Ecrit(b + l, nom, sizeof nom); for (int i = 0; i < 100 && ok; ++i) { if (Lisible(b + t, 8) && memcmp(b + t, neuf, 8)) ok = Ecrit(b + t, neuf, 8); Sleep(100); }
  Journal("jeu : portraits de Black Panther et Cable corriges (%d)", ok); return 0;
}
#include "gold.inc"
#include "module.inc"
static volatile int g_cadence;  // images par seconde voulues, pour Spider-Man qui n'a pas le regulateur de saulob
#include "spider.inc"
#include "compteur.inc"
#include "dlc.inc"
#include "parties.inc"
#include "mua3.inc"
#include "specs.inc"
static int g_essaiSucces;
namespace fin { static void Touche(DL*, float, float, double); }
static bool g_images();
#include "succes.inc"
#include "fin.inc"
#include "lettres.inc"
#include "archive.inc"
int spider::Importe(BYTE* m, const char* n, void* f, void** o) { return fin::Import(m, n, f, o); }
static bool g_images() { return g_im.n > 5; }
static int G_Mesurer() { return Mesurer(); }
// Les accrocs des nouveaux effets touchaient aussi Ultimate Alliance 1, Gold et Spider-Man : meme module graphique, meme attente. « Exact » dans les reglages garde l'attente.
static void AutreJeu(const wchar_t* exe, const wchar_t* dos) { g_monExe = exe; g_monDos = dos; g_regule = false; { char as[16] = "true"; Reglage(kComm, "async_shader_compilation", as, 16); if (strcmp(as, "false")) { if (HANDLE t = CreateThread(0, 0, Module, (void*)(intptr_t)(kAccrocs | kSeul), 0, 0)) CloseHandle(t); } else Journal("jeu : chargement exact des effets, attente gardee"); } Ecran(); if (HANDLE t = CreateThread(0, 0, Suivi, 0, 0, 0)) CloseHandle(t); }
// Ultimate Alliance 1 et Gold : DLSS et FSR 3.1 lisent une copie de la memoire video que le moteur rapide ne tient pas a jour dans ces deux jeux (le pont de pont.inc n'existe que pour MUA 2 et Spider-Man) :
// l'image sortait abimee. Ici, avec le moteur rapide, on les laisse coupes et on lisse les bords autrement. Les reglages de la personne ne changent pas.
namespace sain {
static bool (*g_vrai)(Vue*, Vue*); static bool Est(const Vue* k, const char* n) { return k->n == strlen(n) && !memcmp(k->p, n, k->n); }
static bool Regle(Vue* k, Vue* v) {
  if ((Est(k, "d3d12_fsr3_mode") || Est(k, "d3d12_dlss_mode")) && !Est(v, "off")) { Vue a = {"swap_post_effect", 16}, b = {"fxaa_extreme", 12}, c = {"off", 3}; g_vrai(&a, &b); Journal("jeu : FSR 3.1 / DLSS coupe (il faut le moteur precis dans ce jeu), bords lisses autrement"); return g_vrai(k, &c); }
  return g_vrai(k, v);
}
static void Preparer(const wchar_t* dos) {
  wchar_t f[90]; swprintf(f, 90, L"user_data\\%ls\\game_settings.toml", dos); char mo[16] = "rov", up[32] = "off", ec[16] = "1", aa[32] = "none"; Reglage(kComm, "render_target_path_d3d12", mo, 16);
  if (!Reglage(f, "mua_upscaler", up, 32)) Reglage(kComm, "mua_upscaler", up, 32); if (!Reglage(f, "resolution_scale", ec, 16)) Reglage(kComm, "resolution_scale", ec, 16); if (!Reglage(f, "swap_post_effect", aa, 32)) Reglage(kComm, "swap_post_effect", aa, 32);
  DISPLAY_DEVICEW d; d.cb = sizeof d; char c[160] = "?"; for (DWORD i = 0; EnumDisplayDevicesW(0, i, &d, 0); ++i) if (d.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) WideCharToMultiByte(CP_UTF8, 0, d.DeviceString, -1, c, 160, 0, 0);
  Journal("jeu : %ls, carte %s, moteur %s, agrandissement %s, resolution x%s, lissage %s", dos, c, mo, up, ec, aa); if (strcmp(mo, "rtv") || (strcmp(up, "fsr3") && strcmp(up, "dlss"))) return;
  int n = fin::Import(g_base, "?SetFlagByName@cvar@rex@@YA_NV?$basic_string_view@DU?$char_traits@D@std@@@std@@0@Z", (void*)&Regle, (void**)&g_vrai); Journal("jeu : reglages de depart surveilles (%d)", n);
}
}
static void Jeu2() {
  Ecran(); if (HANDLE t = CreateThread(0, 0, Suivi, 0, 0, 0)) CloseHandle(t);
  Cadences(0x3837120, true); char mo[16] = "rov"; Reglage(L"user_data\\settings.toml", "render_target_path_d3d12", mo, 16); bool rapide = !strcmp(mo, "rtv") && Garder(); Journal("jeu : moteur %s", rapide ? "rapide" : "precis");
  if (g_fr) if (HANDLE t = CreateThread(0, 0, Textes, 0, 0, 0)) CloseHandle(t);
  { wchar_t p[MAX_PATH + 160]; GetModuleFileNameW(g_moi, p, MAX_PATH); wcscpy(wcsrchr(p, L'\\') + 1, L"user_data\\mua2\\0000000000000000\\4156082F\\00000002\\95DB5D24B3A7453E7FFEE499934E8AA0A664E6B841\\dlc.pak"); if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) if (HANDLE t = CreateThread(0, 0, PortraitsDlc, 0, 0, 0)) CloseHandle(t); }
  char fo[16] = "16:9"; if (!Reglage(L"user_data\\mua2\\game_settings.toml", "mua_aspect_ratio", fo, 16)) Reglage(L"user_data\\settings.toml", "mua_aspect_ratio", fo, 16);
  int fl = 0, fh = 0; if (sscanf(fo, "%d:%d", &fl, &fh) == 2 && fh == 9 && fl > 16) if (HANDLE t = CreateThread(0, 0, Largeur, (void*)(intptr_t)(fl * 1000), 0, 0)) CloseHandle(t);
  if (HANDLE t = CreateThread(0, 0, Cadence, 0, 0, 0)) CloseHandle(t);
  if (HANDLE t = CreateThread(0, 0, Gsync, 0, 0, 0)) CloseHandle(t);
  char up[32] = "off", st[16] = "true"; if (!Reglage(L"user_data\\mua2\\game_settings.toml", "mua_upscaler", up, 32)) Reglage(L"user_data\\settings.toml", "mua_upscaler", up, 32);
  bool upsc = !strcmp(up, "dlss") || !strcmp(up, "fsr3"); if (upsc && rapide) { g_pont = true; pont::Preparer(); } char as[16] = "true"; if (!Opt("patch_stable_lights", st, 16)) strcpy(st, "true"); Reglage(L"user_data\\settings.toml", "async_shader_compilation", as, 16);
  intptr_t quoi = (upsc && strcmp(st, "false") ? kLumieres : 0) | (strcmp(as, "false") ? kAccrocs : 0); if (HANDLE t = CreateThread(0, 0, Module, (void*)quoi, 0, 0)) CloseHandle(t);
  if (!upsc) { Journal("jeu : sans DLSS ni FSR 3.1, reglage le plus rapide garde"); return; }  // le 2x ne sert qu'a eux et coute des FPS
  if (!(quoi & kLumieres)) Journal("jeu : lumieres stables coupees");
  static const BYTE avant[] = {0x48, 0x0f, 0xaf, 0xd1, 0x48, 0x89, 0x57, 0x20, 0x0f, 0xb6, 0x8f, 0x10, 0x01, 0x00, 0x00, 0x39, 0x57, 0x38, 0x7d, 0x28};
  BYTE* p = g_base + 0x1834384;
  if (memcmp(p, avant, sizeof avant)) { Journal("jeu : version inconnue, anti-aliasing 2x non debloque"); return; }
  BYTE jmp = 0xeb; Journal("jeu : anti-aliasing 2x au-dela de 1280x720 %s", Poser(p + 18, &jmp, 1) ? "debloque" : "refuse");
}

// ---------------------------------------------------------------- relais vers le vrai version.dll
extern "C" { FARPROC g_f[17]; }
static const char* const kF[17] = {"GetFileVersionInfoA", "GetFileVersionInfoByHandle", "GetFileVersionInfoExA", "GetFileVersionInfoExW", "GetFileVersionInfoSizeA", "GetFileVersionInfoSizeExA", "GetFileVersionInfoSizeExW", "GetFileVersionInfoSizeW", "GetFileVersionInfoW", "VerFindFileA", "VerFindFileW", "VerInstallFileA", "VerInstallFileW", "VerLanguageNameA", "VerLanguageNameW", "VerQueryValueA", "VerQueryValueW"};
#define R(i) extern "C" __attribute__((naked)) void r##i() { __asm__("jmpq *(g_f+8*" #i ")(%rip)"); }
R(0) R(1) R(2) R(3) R(4) R(5) R(6) R(7) R(8) R(9) R(10) R(11) R(12) R(13) R(14) R(15) R(16)

BOOL WINAPI DllMain(HINSTANCE h, DWORD raison, LPVOID) {
  if (raison != DLL_PROCESS_ATTACH) return TRUE;
  g_moi = g_mod = h; DisableThreadLibraryCalls(h);
  wchar_t p[MAX_PATH]; UINT n = GetSystemDirectoryW(p, MAX_PATH - 20); wcscpy(p + n, L"\\version.dll");
  HMODULE v = LoadLibraryW(p); if (!v) return FALSE;
  for (int i = 0; i < 17; ++i) g_f[i] = GetProcAddress(v, kF[i]);
  g_base = (BYTE*)GetModuleHandleW(0); if (!GetModuleFileNameW(0, p, MAX_PATH)) return TRUE;
  const wchar_t* nom = wcsrchr(p, L'\\'); nom = nom ? nom + 1 : p;
  { wchar_t a[MAX_PATH + 40], b[MAX_PATH + 40]; GetModuleFileNameW(h, a, MAX_PATH); wcscpy(wcsrchr(a, L'\\') + 1, L"patch-fr"); CheminPatch(b, L""); b[wcslen(b) - 1] = 0; if (GetFileAttributesW(b) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW(a) != INVALID_FILE_ATTRIBUTES) MoveFileW(a, b); }
  g_fr = LireLangue(); if (_wcsnicmp(nom, L"marvel_ultimate_alliance_", 25)) return TRUE;
  if (!_wcsicmp(nom, L"marvel_ultimate_alliance_bundle.exe")) { if (GetEnvironmentVariableA("RECOMPLAUNCHER", 0, 0) > 0 && wcsstr(GetCommandLineW(), L"--mua_skip_launcher=true")) SetEnvironmentVariableA("FOX_DIRECT", "1"); g_essai = GetEnvironmentVariableA("PATCH_FR_COMPTEUR", 0, 0) > 0; if (g_essai) { g_im.fps = 73; g_im.bas1 = 61; g_im.ms = 13.7f; g_im.regul = 58; g_im.gpu = 97; g_pc.cpu = 38; g_pc.ram = 14.2f; g_pc.ramT = 31.9f; g_pc.vram = 6.4f; g_pc.vramT = 15.9f; g_im.hz = 180; g_im.palier = 90; g_im.n = 200; for (int i = 0; i < 512; ++i) g_im.ecart[i] = .0137 + .004 * sin(i * 1.7) + (i % 37 ? 0 : .012); } spider::Lanceur(); fin::SansMaj(); { static const BYTE v[] = {0x48, 0xc7, 0x85, 0xd0, 0x0a, 0, 0, 0x19, 0, 0, 0}, z = 0; if (!memcmp(g_base + 0x2667f5, v, 11)) Poser(g_base + 0x2667fc, &z, 1); } Lanceur(); if (HANDLE t = CreateThread(0, 0, Titre, 0, 0, 0)) CloseHandle(t); if (Style(g_base, false)) { Prendre(fPlacer, IG("SetCursorScreenPos") "YAXAEBUImVec2@@@Z"); Prendre(fSouris, IG("GetMousePos") "YA?AUImVec2@@XZ"); } }
  else { if (!_wcsicmp(nom, L"marvel_ultimate_alliance_mua2.exe")) Jeu2(); else if (!_wcsicmp(nom, L"marvel_ultimate_alliance_mua1_gold.exe") && gold::Voulu()) gold::Francais(); else if (!_wcsicmp(nom, L"marvel_ultimate_alliance_spiderman.exe")) spider::Preparer(); if (!_wcsicmp(nom, L"marvel_ultimate_alliance_mua1_gold.exe")) sain::Preparer(L"mua1_gold"), AutreJeu(L"marvel_ultimate_alliance_mua1_gold.exe", L"mua1_gold"); else if (!_wcsicmp(nom, L"marvel_ultimate_alliance_mua1.exe")) sain::Preparer(L"mua1"), AutreJeu(L"marvel_ultimate_alliance_mua1.exe", L"mua1"); else if (!_wcsicmp(nom, L"marvel_ultimate_alliance_spiderman.exe")) AutreJeu(L"marvel_ultimate_alliance_spiderman.exe", L"spiderman"); if (Style(g_base, true)) { char x[8]; if (GetEnvironmentVariableA("PATCH_FR_SUCCES", x, 8)) g_essaiSucces = atoi(x); succes::Preparer(); } fin::Preparer(); }
  return TRUE;
}
