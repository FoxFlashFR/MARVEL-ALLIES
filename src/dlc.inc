// ---------------------------------------------------------------- DLC de Marvel Ultimate Alliance 2 (page Jouer)
// Le joueur choisit le dossier de ses DLC (paquets Xbox 360 LIVE/PIRS/CON). Chaque paquet est verifie puis range la ou le jeu les cherche, avec la licence ecrite dans le paquet.
#include <shobjidl.h>
#include <map>
namespace dlc {
typedef std::wstring W; typedef fab::Oct Oct;
static volatile LONG g_travail, g_pct, g_fini; static int g_neufs, g_vus, g_err; static bool g_lu; static std::string g_noms; static int g_nb; static CRITICAL_SECTION g_cs;
static const unsigned kTitre = 0x4156082F;
static unsigned B4(const BYTE* p) { return (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; } static unsigned L3(const BYTE* p) { return p[0] | p[1] << 8 | p[2] << 16; }
static W Racine() { wchar_t p[MAX_PATH]; GetModuleFileNameW(g_moi, p, MAX_PATH); *wcsrchr(p, L'\\') = 0; return W(p) + L"\\user_data\\mua2\\0000000000000000\\4156082F\\"; }
static void Creer(const W& d) { for (size_t i = d.find(L'\\', 3); i != d.npos; i = d.find(L'\\', i + 1)) CreateDirectoryW(d.substr(0, i).c_str(), 0); CreateDirectoryW(d.c_str(), 0); }
static std::string Utf8(const wchar_t* w) { char b[600]; int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, b, sizeof b, 0, 0); return n ? b : ""; }
static void Lister() {
  std::string s; int n = 0; W r = Racine(); WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((r + L"00000002\\*").c_str(), &f);
  if (h != INVALID_HANDLE_VALUE) { do { if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || f.cFileName[0] == L'.') continue; Oct e; wchar_t nom[129] = {}; if (prep::Tout((r + L"Headers\\00000002\\" + f.cFileName + L".header").c_str(), e, 400) && e.size() >= 0x148) for (int i = 0; i < 128; ++i) nom[i] = (wchar_t)(e[8 + 2 * i] << 8 | e[9 + 2 * i]);
    if (!*nom) wcsncpy(nom, f.cFileName, 128); if (g_fr) { if (!wcscmp(nom, L"Juggernaut Playable Character")) wcscpy(nom, L"Le Fl\u00e9au"); else if (!wcscmp(nom, L"More Awesome Characters")) wcscpy(nom, L"6 personnages et 4 missions (More Awesome Characters)"); }
    if (n++) s += "  \xE2\x80\xA2  "; s += Utf8(nom); } while (FindNextFileW(h, &f)); FindClose(h); }
  EnterCriticalSection(&g_cs); g_noms = s; g_nb = n; LeaveCriticalSection(&g_cs);
}
struct Paquet {
  fab::Fich f; Oct t; int64_t base = 0; int k = 1; unsigned table = 0, nt = 0; std::map<unsigned, Oct> tables;
  bool ouvrir(const W& p) { if (!f.ouvrir(_wfopen(p.c_str(), L"rb")) || f.taille < 0xC000 || !f.lire(0, 0x1711, t)) return false; if (memcmp(&t[0], "LIVE", 4) && memcmp(&t[0], "PIRS", 4) && memcmp(&t[0], "CON ", 4)) return false; if (B4(&t[0x344]) != 2 || B4(&t[0x360]) != kTitre || B4(&t[0x3a9])) return false; base = (B4(&t[0x340]) + 0xfffu) & ~0xfffu; k = t[0x37b] & 1 ? 1 : 2; nt = t[0x37c] | t[0x37d] << 8; table = L3(&t[0x37e]); return true; }
  int64_t ou(unsigned n) const { int64_t a = n + (int64_t)(n / 0xAA + 1) * k; if (n >= 0xAA) a += (int64_t)(n / 0x70E4 + 1) * k; if (n >= 0x70E4) a += k; return base + a * 0x1000; }
  bool bloc(unsigned n, Oct& o, unsigned& suiv, bool verif) { if (!f.lire(ou(n), 0x1000, o)) return false; unsigned d = n / 0xAA; Oct& h = tables[d]; if (h.empty()) { bool bon = false; for (int q = k; q >= 1 && !bon; --q) { Oct x; if (!f.lire(ou(d * 0xAA) - 0x1000 * q, 0x1000, x)) return false; fab::Sha1 s; uint8_t e[20]; s.plus(o.data(), 0x1000); s.fin(e); bon = !memcmp(e, &x[(n % 0xAA) * 0x18], 20); if (bon || q == 1) h = x; } }
    const BYTE* e = &h[(n % 0xAA) * 0x18]; suiv = e[0x15] << 16 | e[0x16] << 8 | e[0x17]; if (verif) { fab::Sha1 s; uint8_t q[20]; s.plus(o.data(), 0x1000); s.fin(q); if (memcmp(q, e, 20)) return false; } return true; }
  unsigned licence() const { unsigned m = 0; for (int i = 0; i < 16; ++i) if (B4(&t[0x238 + 16 * i])) m |= B4(&t[0x234 + 16 * i]); return m; }
};
static bool Vider(const W& d) { WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return true; do { if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..")) continue; W q = d + L"\\" + f.cFileName; if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) Vider(q); else DeleteFileW(q.c_str()); } while (FindNextFileW(h, &f)); FindClose(h); return RemoveDirectoryW(d.c_str()); }
static int Installer(const W& src, int fait, int total) {  // 0 rien, 1 neuf, 2 deja la, -1 abime
  Paquet p; if (!p.ouvrir(src)) return 0; W nom = src.substr(src.rfind(L'\\') + 1), r = Racine(), dst = r + L"00000002\\" + nom; if (nom.size() > 42) return -1;
  unsigned lic = p.licence(); W ent = r + L"Headers\\00000002\\" + nom + L".header"; Oct av; if (prep::Tout(ent.c_str(), av, 400) && av.size() >= 0x14c) { unsigned a; memcpy(&a, &av[0x148], 4); lic |= a; }
  bool la = GetFileAttributesW(dst.c_str()) != INVALID_FILE_ATTRIBUTES && !av.empty();
  if (!la) {
    wchar_t tm[MAX_PATH + 40]; CheminPatch(tm, L"dlc_en_cours"); W tmp = tm; Vider(tmp); Creer(tmp); struct Ent { std::string n; bool dir, suite; unsigned deb, par, taille; }; std::vector<Ent> es; Oct b; unsigned bl = p.table, sv; uint64_t tout = 0, lu = 0;
    for (unsigned i = 0; i < p.nt; ++i) { if (!p.bloc(bl, b, sv, true)) return -1; for (int j = 0; j < 64; ++j) { const BYTE* e = &b[64 * j]; int l = e[40] & 0x3f; Ent x; x.n.assign((const char*)e, l); x.dir = (e[40] & 0x80) != 0; x.suite = (e[40] & 0x40) != 0; x.deb = L3(e + 47); x.par = e[50] << 8 | e[51]; x.taille = B4(e + 52); for (char c : x.n) if (strchr("\\/:*?\"<>|", c) || (BYTE)c < 32) return -1; if (x.n == "." || x.n == "..") return -1; es.push_back(x); if (l && !x.dir) tout += x.taille; } bl = sv; }
    for (size_t i = 0; i < es.size(); ++i) { if (es[i].n.empty()) continue; W c; unsigned q = (unsigned)i; for (int g = 0; q != 0xffff; ++g) { if (g > 16 || q >= es.size()) return -1; wchar_t w[70]; int l = MultiByteToWideChar(1252, 0, es[q].n.c_str(), -1, w, 70); c = L"\\" + W(w, l ? l - 1 : 0) + c; q = es[q].par; } c = tmp + c; if (es[i].dir) { Creer(c); continue; } Creer(c.substr(0, c.rfind(L'\\')));
      FILE* o = _wfopen(c.c_str(), L"wb"); if (!o) return -1; unsigned n = es[i].deb, reste = es[i].taille; bool ok = true; while (ok && reste) { ok = p.bloc(n, b, sv, true); unsigned m = reste < 0x1000 ? reste : 0x1000; ok = ok && fwrite(b.data(), 1, m, o) == m; reste -= m; lu += m; n = es[i].suite ? n + 1 : sv; g_pct = (LONG)(100 * (fait + (tout ? (double)lu / tout : 1)) / total); } if (fclose(o) || !ok) { Vider(tmp); return -1; } }
    Creer(r + L"00000002"); Vider(dst); if (!MoveFileExW(tmp.c_str(), dst.c_str(), 0)) { Vider(tmp); return -1; }
  }
  Oct h; fab::P4(h, 1); fab::P4(h, 2); h.insert(h.end(), &p.t[0x411], &p.t[0x411] + 256); std::string a = Utf8(nom.c_str()); a.resize(42); h.insert(h.end(), a.begin(), a.end()); h.resize(0x138); h.resize(0x140); fab::P4(h, kTitre); h.resize(0x148); fab::E(h, lic); Creer(r + L"Headers\\00000002"); FILE* o = _wfopen(ent.c_str(), L"wb"); if (!o) return -1; bool ok = fwrite(h.data(), 1, h.size(), o) == h.size(); ok = !fclose(o) && ok;
  Journal("dlc : %ls %s, licence %x", nom.c_str(), la ? "deja la" : "installe", lic); return ok ? la ? 2 : 1 : -1;
}
static void Chercher(const W& d, int prof, std::vector<W>& v, int& n) {
  DWORD at = GetFileAttributesW(d.c_str()); if (at == INVALID_FILE_ATTRIBUTES) return; if (!(at & FILE_ATTRIBUTE_DIRECTORY)) { Paquet p; if (p.ouvrir(d)) v.push_back(d); return; }
  WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return;
  do { if (f.cFileName[0] == L'.' || f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT || ++n > 30000) continue; bool dir = f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY; if (dir ? prof > 0 : (f.nFileSizeHigh || f.nFileSizeLow >= 0xC000) && wcslen(f.cFileName) <= 42) { if (dir) Chercher(d + L"\\" + f.cFileName, prof - 1, v, n); else { Paquet p; if (p.ouvrir(d + L"\\" + f.cFileName)) v.push_back(d + L"\\" + f.cFileName); } } } while (FindNextFileW(h, &f)); FindClose(h);
}
static DWORD WINAPI Fil(void*) {
  std::vector<W> ch; wchar_t ess[1024]; if (GetEnvironmentVariableW(L"MARVEL_ALLIES_DLC", ess, 1024)) ch.push_back(ess); else {
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); IFileOpenDialog* o = 0; if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, 0, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog, (void**)&o))) {
      o->SetOptions(FOS_PICKFOLDERS | FOS_ALLOWMULTISELECT | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST); o->SetTitle(g_fr ? L"Choisis le ou les dossiers de tes DLC" : L"Choose your DLC folder(s)"); IShellItemArray* a = 0; DWORD n = 0;
      if (SUCCEEDED(o->Show(g_sonFen)) && SUCCEEDED(o->GetResults(&a)) && SUCCEEDED(a->GetCount(&n))) for (DWORD i = 0; i < n; ++i) { IShellItem* it; LPWSTR s; if (SUCCEEDED(a->GetItemAt(i, &it))) { if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &s))) ch.push_back(s), CoTaskMemFree(s); it->Release(); } }
      if (a) a->Release(); o->Release(); } CoUninitialize(); }
  if (ch.empty()) { InterlockedExchange(&g_travail, 0); return 0; }
  g_pct = 0; InterlockedExchange(&g_travail, 2); std::vector<W> v; int n = 0; g_neufs = g_vus = g_err = 0; try { for (auto& c : ch) Chercher(c, 5, v, n); for (size_t i = 0; i < v.size(); ++i) { int r = Installer(v[i], (int)i, (int)v.size()); if (r == 1) ++g_neufs; if (r == 2) ++g_vus; if (r < 0) ++g_err, Journal("dlc : %ls abime ou illisible", v[i].c_str()); } } catch (...) { ++g_err; }
  Journal("dlc : %d paquets trouves, %d neufs, %d deja la, %d rates", (int)v.size(), g_neufs, g_vus, g_err); InterlockedExchange(&g_travail, 3); return 0;
}
static bool g_mienne; static double g_tMsg = -99;
static void Suite() {  // une fois par image, quelle que soit la page
  wchar_t x[MAX_PATH + 40];
  if (g_travail == 2 && !g_occupe) g_occupe = g_mienne = true;
  if (g_travail == 3) { if (g_mienne) g_occupe = g_mienne = false; Lister(); g_travail = 0; g_fini = 1; g_tMsg = g_t; if (g_neufs) { CheminPatch(x, L"etat.txt"); DeleteFileW(x); prep::g_rate = false; prep::g_vite = true; prep::g_vu = false; } Fx(g_neufs ? fxValider : fxRetour); }
}
static void Page(void* ui) {  // sous « Afficher ce lanceur »
  wchar_t x[MAX_PATH + 40]; prep::Jeu(x, L"default.xex"); if (!prep::La(x)) return; if (!g_lu) { g_lu = true; InitializeCriticalSection(&g_cs); Lister(); }
  static std::string t; char b[200]; EnterCriticalSection(&g_cs); std::string noms = g_noms; int nb = g_nb; LeaveCriticalSection(&g_cs);
  if (g_travail == 2) { snprintf(b, sizeof b, g_fr ? "Installation des DLC... %ld %%" : "Installing the DLC... %ld%%", g_pct); t = b; }
  else if (g_fini && g_t - g_tMsg < 12 && !g_neufs && !g_vus) t = g_err ? (g_fr ? "Ce DLC est ab\xC3\xAEm\xC3\xA9 ou il manque de la place sur le disque." : "This DLC is damaged, or the disk is full.") : (g_fr ? "Aucun DLC de Marvel Ultimate Alliance 2 ici. S'il est en .zip ou .rar, d\xC3\xA9" "compresse-le d'abord." : "No Marvel Ultimate Alliance 2 DLC here. If it is a .zip or .rar, unpack it first.");
  else if (nb) t = (g_fr ? nb > 1 ? "Install\xC3\xA9s : " : "Install\xC3\xA9 : " : "Installed: ") + noms;
  else t = g_fr ? "Personnages et missions en plus. Choisis le dossier de tes DLC Xbox 360." : "More characters and missions. Choose the folder of your Xbox 360 DLC.";
  Ligne(ui, "DLC", t.c_str()); static const char* const n[] = {"Add DLC..."}; if (Choisir(ui, "patch_dlc", n, 1, -1) == 0 && !g_occupe && !InterlockedCompareExchange(&g_travail, 1, 0)) { if (HANDLE h = CreateThread(0, 0, Fil, 0, 0, 0)) CloseHandle(h); else g_travail = 0; }
}
}  // namespace dlc
