// Installe un jeu depuis l'image (.iso) du disque Xbox 360 du joueur, sans fenetre. L'image n'est que lue.
#pragma once
#include <functional>
#include <algorithm>
#include <stdint.h>
#include <string.h>
namespace disque {
typedef std::vector<uint8_t> Oct;
static uint32_t B4(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; } static uint32_t L4(const uint8_t* p) { uint32_t v; memcpy(&v, p, 4); return v; }
struct Fich { HANDLE h = INVALID_HANDLE_VALUE; int64_t taille = 0; ~Fich() { if (h != INVALID_HANDLE_VALUE) CloseHandle(h); }
  bool ouvrir(const W& p) { h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0); LARGE_INTEGER t; if (h == INVALID_HANDLE_VALUE || !GetFileSizeEx(h, &t)) return false; taille = t.QuadPart; return true; }
  bool lire(int64_t p, uint32_t n, uint8_t* o) { if (p < 0 || p + (int64_t)n > taille) return false; OVERLAPPED v = {}; v.Offset = (DWORD)p; v.OffsetHigh = (DWORD)(p >> 32); DWORD l; return ReadFile(h, o, n, &l, &v) && l == n; }
  bool lire(int64_t p, uint32_t n, Oct& o) { o.resize(n); return lire(p, n, o.data()); } };
struct Entree { W nom; bool dir; int64_t ou; uint32_t taille; };
static bool NomBon(const std::string& s) { if (s.empty() || s == "." || s == "..") return false; for (char c : s) if ((uint8_t)c < 32 || strchr("\\/:*?\"<>|", c)) return false; return true; }
static W Large(const std::string& s) { wchar_t w[300]; int n = MultiByteToWideChar(1252, 0, s.c_str(), -1, w, 300); return n ? W(w, n - 1) : L""; }
struct Disque { Fich f; int64_t base = -1; std::vector<Entree> es;
  bool parcourir(uint32_t sec, uint32_t n, const W& dans, int prof) { if (!n) return true; Oct t; if (prof > 12 || n > 1u << 24 || !f.lire(base + (int64_t)sec * 2048, n, t)) return false; std::vector<uint32_t> file = {0}; std::vector<bool> vu(n / 4 + 1);
    while (!file.empty()) { uint32_t p = file.back(); file.pop_back(); if (p + 14 > n || vu[p / 4]) continue; vu[p / 4] = true; const uint8_t* e = &t[p]; uint32_t g = e[0] | e[1] << 8, d = e[2] | e[3] << 8; if (g == 0xffff && d == 0xffff) continue; if (g && g != 0xffff) file.push_back(g * 4); if (d && d != 0xffff) file.push_back(d * 4);
      uint32_t l = e[13]; std::string s; if (p + 14 + l <= n) s.assign((const char*)e + 14, l); if (!NomBon(s)) continue; W c = dans + Large(s); uint32_t se = L4(e + 4), ta = L4(e + 8); if (e[12] & 0x10) { if (_wcsicmp(c.c_str(), L"$SystemUpdate")) { es.push_back({c, true, 0, 0}); if (!parcourir(se, ta, c + L"\\", prof + 1)) return false; } } else es.push_back({c, false, base + (int64_t)se * 2048, ta}); } return true; }
  bool essai(int64_t b) { Oct t; if (!f.lire(b + 32 * 2048, 28, t) || memcmp(t.data(), "MICROSOFT*XBOX*MEDIA", 20)) return false; base = b; es.clear(); return parcourir(L4(&t[20]), L4(&t[24]), L"", 0) && !es.empty(); }
  bool ouvrir(const W& p) { if (f.ouvrir(p)) for (int64_t b : {0xFD90000ll, 0ll, 0x2080000ll, 0x18300000ll, 0x89D80000ll}) if (essai(b)) return true; return false; }
  int64_t total() const { int64_t n = 0; for (auto& e : es) n += e.taille; return n; } const Entree* un(const wchar_t* n) const { for (auto& e : es) if (!e.dir && !_wcsicmp(e.nom.c_str(), n)) return &e; return 0; }
  bool sortir(const W& dst, std::function<void(int64_t)> av) { Oct b(1 << 20); int64_t fait = 0; if (!Creer(dst)) return false; for (auto& e : es) { W c = dst + L"\\" + e.nom; if (e.dir) { if (!Creer(c)) return false; continue; } if (!Creer(c.substr(0, c.rfind(L'\\')))) return false;
      HANDLE o = CreateFileW(c.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (o == INVALID_HANDLE_VALUE) return false; bool ok = true; for (uint32_t q = 0; ok && q < e.taille;) { uint32_t m = std::min<uint32_t>((uint32_t)b.size(), e.taille - q); DWORD l; ok = f.lire(e.ou + q, m, b.data()) && WriteFile(o, b.data(), m, &l, 0) && l == m; q += m; fait += m; av(fait); } CloseHandle(o); if (!ok) return false; } return true; } };
struct Fiche { uint32_t titre = 0, media = 0; };
static Fiche LireFiche(const Oct& d) { Fiche r; if (d.size() < 0x200 || memcmp(d.data(), "XEX2", 4)) return r; uint32_t n = B4(&d[0x14]); for (uint32_t i = 0; i < n && 0x20 + 8 * i <= d.size(); ++i) if (B4(&d[0x18 + 8 * i]) == 0x40006) { uint32_t o = B4(&d[0x1c + 8 * i]); if (o + 24 <= d.size()) r.media = B4(&d[o]), r.titre = B4(&d[o + 12]); break; } return r; }

// Les trois versions que le moteur sait lire. Les empreintes viennent du README de saulob.
struct Jeu { const wchar_t *opt, *dos; const char *id, *nom; uint32_t titre, media, xex; const char* sha; };
static const Jeu kJeux[] = {
  {L"--mua2=", L"mua2", "mua2", "Marvel: Ultimate Alliance 2", 0x4156082F, 0x39B3E2C9, 12664832, "2613dc17af39cefacb7226855f62281d83b6e991c9d467d9e8ebb0a681ab0440"},
  {L"--mua1gold=", L"mua1-gold", "mua1gold", "Marvel: Ultimate Alliance Gold Edition", 0x415607DA, 0x5A20A6D4, 3981312, "06d1d7811e1668a5c16afef5102ca59b00684dc1ea6184849418f59f022b86b7"},
  {L"--mua1=", L"mua1", "mua1", "Marvel: Ultimate Alliance", 0x415607DA, 0x26848425, 3850240, "44e5eec135073224f2abe09deaef765a6d130c81aa575d5c376338f470bef92a"}};
static bool Installe(const W& d, const Jeu& j) { long long n; return La(d + L"\\game\\" + j.dos + L"\\default.xex", &n) && n == j.xex; }
static void Vider(const W& p) { if (p.size() < 12 || p.compare(p.size() - 9, 9, L".en cours") || !Rep(p)) return; W z = p + L'\0'; SHFILEOPSTRUCTW o = {}; o.wFunc = FO_DELETE; o.pFrom = z.c_str(); o.fFlags = FOF_NO_UI; SHFileOperationW(&o); }
// 0 : fait. Sinon la phrase a montrer ; mauvais : c'est l'image choisie qui ne va pas.
static std::string Installer(const W& d, const Jeu& j, const W& iso, bool& mauvais, std::function<void(float)> av) {
  mauvais = true; Disque q; if (!q.ouvrir(iso)) return "This file isn't an Xbox 360 disc image, or it's incomplete."; auto x = q.un(L"default.xex"); Oct b; if (!x || x->taille > 1u << 26 || !q.f.lire(x->ou, x->taille, b)) return "This disc image is incomplete: default.xex can't be read.";
  Fiche f = LireFiche(b); if (f.titre != j.titre || f.media != j.media) { for (auto& k : kJeux) if (k.titre == f.titre && k.media == f.media) return std::string("This is ") + k.nom + ". Choose the disc image of " + j.nom + "."; for (auto& k : kJeux) if (k.titre == f.titre) return std::string("This is another version of the disc. ") + j.nom + " needs the one with Media ID " + [&] { char m[12]; sprintf(m, "%08X", j.media); return std::string(m); }() + "."; return std::string("This is another game. Choose the disc image of ") + j.nom + "."; }
  Sha s; s.plus(b.data(), b.size()); if (s.fin() != j.sha) return std::string("This disc image was changed or is damaged: its default.xex isn't the one of ") + j.nom + "."; mauvais = false;
  ULARGE_INTEGER l; const int64_t tout = q.total(); if (GetDiskFreeSpaceExW(d.substr(0, 3).c_str(), &l, 0, 0) && (int64_t)l.QuadPart < tout + (300ll << 20)) { char m[120]; sprintf(m, "Not enough space: %.1f GB must be free on this drive.", (tout + (300ll << 20)) / 1073741824.0); return m; }
  const W dst = d + L"\\game\\" + j.dos, t = dst + L".en cours"; Vider(t); if (!q.sortir(t, [&](int64_t n) { av((float)((double)n / (tout ? tout : 1))); })) { Vider(t); return "The game's files could not be copied: the drive is full, or the disc image can't be read to its end."; }
  if (Rep(dst)) { const W v = dst + L".ancien.en cours"; Vider(v); if (!MoveFileExW(dst.c_str(), v.c_str(), 0)) return "The game's folder is in use. Close the game, then try again."; if (!MoveFileExW(t.c_str(), dst.c_str(), 0)) { MoveFileExW(v.c_str(), dst.c_str(), 0); return "The game's folder is in use. Close the game, then try again."; } Vider(v); return ""; }
  return MoveFileExW(t.c_str(), dst.c_str(), 0) ? "" : "The game's folder could not be created."; }
}
