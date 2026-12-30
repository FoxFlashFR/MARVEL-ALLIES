// Ultrawide pour MUA3 Native (Marvel Ultimate Alliance 3, portage PC de KaikoClanworth1).
// Petit relais version.dll pose a cote de mua3.exe : aucun fichier du jeu n'est lu, copie ni modifie, tout se passe en memoire. L'enlever suffit a revenir en arriere.
// Meme principe que l'ultrawide que l'auteur a ajoute a son code le 27/12/2026 (pas encore dans une version publiee) :
//  1. le jeu calcule ses cameras avec une constante 16/9 : on y met la forme de l'ecran, il montre donc plus de decor sur les cotes ;
//  2. l'image finale (toujours 1920x1080 unites pour le jeu) est affichee a cette forme au lieu de 16/9 avec des bandes ;
//  3. l'interface et les menus, dessines directement dans l'image finale, sont resserres au milieu pour garder leurs proportions.
// Des qu'une version du portage le fait elle-meme, ce fichier ne fait plus rien.
#include <windows.h>
#include <d3d11.h>
#include <d3d10.h>
#include <dxgi.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include <string.h>
#include <objidl.h>
#include <gdiplus.h>
#include <d3dcompiler.h>
#include <vector>
#include <algorithm>
#include <unordered_map>
#undef min
#undef max
static bool g_vk; static HMODULE g_moi; static BYTE* g_exe; static wchar_t g_dos[1024]; static float g_forme; static volatile LONG g_pose; static BYTE* volatile g_mem;
extern "C" { void* r_t[17]; }
#define R(i) extern "C" __attribute__((naked)) void r##i() { __asm__("jmp *r_t+8*" #i "(%rip)"); }
R(0) R(1) R(2) R(3) R(4) R(5) R(6) R(7) R(8) R(9) R(10) R(11) R(12) R(13) R(14) R(15) R(16)
static const char* const kF[17] = {"GetFileVersionInfoA", "GetFileVersionInfoByHandle", "GetFileVersionInfoExA", "GetFileVersionInfoExW", "GetFileVersionInfoSizeA", "GetFileVersionInfoSizeExA", "GetFileVersionInfoSizeExW", "GetFileVersionInfoSizeW", "GetFileVersionInfoW", "VerFindFileA", "VerFindFileW", "VerInstallFileA", "VerInstallFileW", "VerLanguageNameA", "VerLanguageNameW", "VerQueryValueA", "VerQueryValueW"};
extern "C" __declspec(dllexport) const char MUA3_ULTRAWIDE_FOXFLASH[] = "MUA3 ultrawide FoxFlashFR 17";
static void Journal(const char* f, ...) { static bool neuf = true; wchar_t p[1100]; swprintf(p, 1100, L"%ls\\ultrawide.log", g_dos); FILE* h = _wfopen(p, neuf ? L"w" : L"a"); neuf = false; if (!h) return; va_list a; va_start(a, f); vfprintf(h, f, a); va_end(a); fputc('\n', h); fclose(h); }

// ---------------------------------------------------------------- 1. la constante du jeu
static const DWORD64 kEspace = 1ull << 39, kCode = 0x8000000ull, kForme = 0x1865ed4, kPas = 0x19f33d8;  // main+..., mise a jour 4.0.1 du jeu
static LPVOID(WINAPI* oAlloc)(LPVOID, SIZE_T, DWORD, DWORD);
static bool Lisible(const BYTE* p, bool ecrire) { MEMORY_BASIC_INFORMATION m; return VirtualQuery(p, &m, sizeof m) && m.State == MEM_COMMIT && (ecrire ? m.Protect == PAGE_READWRITE || m.Protect == PAGE_EXECUTE_READWRITE : !(m.Protect & (PAGE_NOACCESS | PAGE_GUARD))); }
static BYTE* volatile g_mod[16]; static volatile LONG g_nMod;
static DWORD WINAPI Guetter(void*) {  // le module principal est recopie en memoire au demarrage, bien avant que le jeu ne tourne
  const float vieux = 16.f / 9, tiers = 1.f / 30; for (DWORD t0 = GetTickCount(); GetTickCount() - t0 < 180000;) {
    for (int i = 0; i < g_nMod && i < 16; ++i) { BYTE* b = g_mod[i]; if (!b || !Lisible(b + kForme, true) || !Lisible(b + kPas, false)) continue;
      if (memcmp(b + kForme, &vieux, 4) || memcmp(b + kPas + 4, &tiers, 4)) continue; memcpy(b + kForme, &g_forme, 4); InterlockedExchange(&g_pose, 1); Journal("forme de l'ecran posee dans le jeu : %.3f au lieu de 1.778", g_forme); return 0; }
    Sleep(1);
  }
  Journal("le jeu n'a pas ete reconnu (autre version ?) : rien n'est change"); return 0;
}
static LPVOID WINAPI Alloc(LPVOID p, SIZE_T n, DWORD t, DWORD pr) {
  LPVOID r = oAlloc(p, n, t, pr); DWORD e = GetLastError();
  if (r && !p && n == kEspace && t == MEM_RESERVE && !g_mem) { g_mem = (BYTE*)r; if (HANDLE h = CreateThread(0, 0, Guetter, 0, 0, 0)) { SetThreadPriority(h, THREAD_PRIORITY_HIGHEST); CloseHandle(h); } }
  else if (r && g_mem && (BYTE*)p >= g_mem + kCode && (BYTE*)p < g_mem + kCode + 0x20000000 && n > kPas + 8 && g_nMod < 16) { g_mod[g_nMod] = (BYTE*)p; InterlockedIncrement(&g_nMod); }
  SetLastError(e); return r;
}

// ---------------------------------------------------------------- 2 et 3. l'image finale et l'interface
typedef ID3D11DeviceContext Ctx; typedef ID3D11ShaderResourceView SRV; typedef ID3D11RenderTargetView RTV;
static Ctx* g_ctx; static ID3D11Texture2D* g_image;  // la texture affichee a l'ecran (comparee, jamais utilisee)
static struct { void *a, *de; } g_lien[24]; static int g_nLien; static void* g_avant;  // qui a ete recopie dans quoi ; derniere etape avant l'image finale
static struct { void* t; unsigned vu; } g_cible[12]; static unsigned g_n; static bool g_dansCible; static void* g_rt;
static SRWLOCK g_v = SRWLOCK_INIT; static std::unordered_map<void*, DWORD> g_ps;  // textures que lit chaque programme
static std::unordered_map<void*, int> g_psn;  // dernier registre d'entree vraiment lu par chaque programme de pixels
static HRESULT(STDMETHODCALLTYPE* oPS)(ID3D11Device*, const void*, SIZE_T, ID3D11ClassLinkage*, ID3D11PixelShader**);
// Le jeu recoit une enveloppe a la place du contexte d'affichage : meme forme, chaque fonction renvoie a la vraie, sauf celles qui nous interessent.
// (Modifier les fonctions de Windows ne tient pas : il remet les siennes sans arret, et une image sur deux passait a cote.)
struct Env { void** vt; Ctx* c; }; extern "C" void* const g_renvois[115]; static void* g_vt[115];
static inline void oDI(Ctx* c, UINT n, UINT a, INT b) { c->DrawIndexed(n, a, b); } static inline void oDraw(Ctx* c, UINT n, UINT a) { c->Draw(n, a); }
static bool g_compteur, g_actif, g_bords;
#include "../src/bruit.h"
#include "succes3.h"
#include "compteur.inc"
static void Accrocher(void** vt, int i, void* mien, void** orig) { if (vt[i] == mien) return; HMODULE q = 0; if (*orig && (!GetModuleHandleExW(6, (LPCWSTR)vt[i], &q) || q != GetModuleHandleW(L"d3d11.dll"))) return; /* une superposition (Steam...) est passee apres nous : elle nous appelle deja */ DWORD a; if (!VirtualProtect(vt + i, 8, PAGE_READWRITE, &a)) return; *orig = vt[i]; InterlockedExchangePointer(vt + i, mien); VirtualProtect(vt + i, 8, a, &a); }
static DWORD Lues(const BYTE* p, SIZE_T n) {  // emplacements t0..t31 declares par le programme (morceau SHEX/SHDR du DXBC)
  if (n < 32 || memcmp(p, "DXBC", 4)) return 0; DWORD nb = *(DWORD*)(p + 28), m = 0; if (nb > 64 || 32 + nb * 4 > n) return 0;
  for (DWORD i = 0; i < nb; ++i) { DWORD o = *(DWORD*)(p + 32 + i * 4); if (o + 16 > n || (memcmp(p + o, "SHEX", 4) && memcmp(p + o, "SHDR", 4))) continue; const DWORD *t = (const DWORD*)(p + o + 8), *f = t + *(DWORD*)(p + o + 4) / 4; if ((const BYTE*)f > p + n) return 0;
    for (t += 2; t < f;) { DWORD op = *t & 0x7ff, l = op == 53 ? t[1] : (*t >> 24) & 0x7f; if (!l || t + l > f) break; if (op == 88 && l >= 4 && t[2] < 32) m |= 1u << t[2]; t += l; } }
  return m;
}
static int Entrees(const BYTE* p, SIZE_T n) {
  if (n < 32 || memcmp(p, "DXBC", 4)) return 99; DWORD nb = *(DWORD*)(p + 28); if (nb > 64 || 32 + nb * 4 > n) return 99;
  for (DWORD i = 0; i < nb; ++i) { DWORD o = *(DWORD*)(p + 32 + i * 4); if (o + 16 > n || memcmp(p + o, "ISGN", 4)) continue; DWORD t = *(DWORD*)(p + o + 4), k = *(DWORD*)(p + o + 8); if (o + 8 + t > n || k > 40 || 8 + k * 24 > t) return 99; int m = 0; for (DWORD j = 0; j < k; ++j) { const DWORD* e = (const DWORD*)(p + o + 16 + j * 24); if (e[2] <= 1 && e[5] >> 8 & 15 && (int)e[4] > m) m = e[4]; } return m; }
  return 99;
}
static HRESULT STDMETHODCALLTYPE PS(ID3D11Device* d, const void* c, SIZE_T n, ID3D11ClassLinkage* l, ID3D11PixelShader** r) {
  HRESULT h = oPS(d, c, n, l, r); if (SUCCEEDED(h) && r && *r) { DWORD m = Lues((const BYTE*)c, n); int k = Entrees((const BYTE*)c, n); AcquireSRWLockExclusive(&g_v); g_ps[*r] = m; g_psn[*r] = k; ReleaseSRWLockExclusive(&g_v); } return h;
}
static ID3D11Texture2D* Tex(ID3D11View* v, D3D11_TEXTURE2D_DESC* d) {  // sans garder de reference
  if (!v) return 0; ID3D11Resource* r = 0; v->GetResource(&r); if (!r) return 0; D3D11_RESOURCE_DIMENSION k; r->GetType(&k); ID3D11Texture2D* t = k == D3D11_RESOURCE_DIMENSION_TEXTURE2D ? (ID3D11Texture2D*)r : 0; if (t && d) t->GetDesc(d); r->Release(); return t;
}
static bool Ecran(const D3D11_TEXTURE2D_DESC& d) { int a = abs((int)(d.Width * 9) - (int)(d.Height * 16)); return d.Width >= 240 && d.Height >= 135 && d.BindFlags & (D3D11_BIND_RENDER_TARGET | D3D11_BIND_DEPTH_STENCIL) && a <= (int)(d.Width * 9 / 16); }
static bool Cible(void* t) { for (auto& c : g_cible) if (c.t && c.t == t && g_n - c.vu < 600) return true; return false; }
static void Noter(void* t) {  // le jeu alterne trois images : chacune est revue sans arret
  int v = 0; for (int i = 0; i < 12; ++i) { if (g_cible[i].t == t) { g_cible[i].vu = g_n; return; } if (!g_cible[i].t || g_n - g_cible[i].vu > g_n - g_cible[v].vu) v = i; if (!g_cible[i].t) break; }
  g_cible[v].t = t; g_cible[v].vu = g_n; static int dit; if (dit < 6) { ++dit; Journal("image finale du jeu reperee (%d)", dit); }
}
static void Lier(void* a, void* de) { if (a == g_avant && a != de) { Noter(de); Cadence(); } for (auto& l : g_lien) if (l.a == a) { l.de = de; return; } g_lien[g_nLien++ % 24] = {a, de}; }
static void Remonter() { void* t = g_image; g_avant = 0; for (int k = 0; k < 5; ++k) { void* d = 0; for (auto& l : g_lien) if (l.a && l.a == t) d = l.de; if (!d || d == t) break; g_avant = t; t = d; } if (g_avant) Noter(t); }
static void STDMETHODCALLTYPE OM(Env* x, UINT n, RTV* const* r, ID3D11DepthStencilView* d) {
  Ctx* c = x->c; c->OMSetRenderTargets(n, r, d); if (c != g_ctx || !g_actif) return; g_rt = n && r && r[0] ? Tex(r[0], 0) : 0; g_dansCible = g_rt && Cible(g_rt);
}
static void STDMETHODCALLTYPE Copie(Env* x, ID3D11Resource* a, ID3D11Resource* b) {
  Ctx* c = x->c; c->CopyResource(a, b); if (c != g_ctx || !g_actif || !a || !b) return; D3D11_RESOURCE_DIMENSION k; a->GetType(&k); if (k != D3D11_RESOURCE_DIMENSION_TEXTURE2D) return; D3D11_TEXTURE2D_DESC d; ((ID3D11Texture2D*)a)->GetDesc(&d); if (Ecran(d)) Lier(a, b);
}
static bool g_film;  // le dernier dessin lit une image en niveaux de gris : un film
static int Nature(Ctx* c, UINT* tl, UINT* th) {  // ce que lit ce dessin : 2 une image de la taille de l'ecran (decor, flou, fondu : il doit tout remplir), 1 une vraie image, 0 rien qu'une couleur
  ID3D11PixelShader* p = 0; c->PSGetShader(&p, 0, 0); if (!p) return 2; DWORD m = 0; bool su; AcquireSRWLockShared(&g_v); auto i = g_ps.find(p); if ((su = i != g_ps.end())) m = i->second; ReleaseSRWLockShared(&g_v); p->Release(); if (!su) return 2; if (!m) return 0;
  SRV* s[32] = {}; c->PSGetShaderResources(0, 32, s); int r = 0; for (int k = 0; k < 32; ++k) { D3D11_TEXTURE2D_DESC d; if (m >> k & 1 && Tex(s[k], &d)) { if (Ecran(d)) r = 2; else if (!r && (d.Width > 16 || d.Height > 16)) r = 1; if (d.Width > *tl) *tl = d.Width, *th = d.Height, g_film = d.Format == DXGI_FORMAT_R8_UNORM || d.Format == DXGI_FORMAT_R8_TYPELESS; } if (s[k]) s[k]->Release(); } return r;
}
#include "lueur.inc"
#include "interface.inc"
#include "dessous.inc"
static void hud_Ok() { if (g_vk) hud::Reussi(); }
static void hud_Perdu() { if (g_x2 || g_bords) hud::Perdu(); }
static bool A_cote() { return g_pose && hud::g_actifH && !hud::g_menu && hud::g_coin; } static bool En_menu() { return g_pose && hud::g_actifH && hud::g_menu; } static void Vider3() { hud::Vider(); }
struct Serre {  // resserre le dessin en cours au milieu, puis remet tout comme avant
  Ctx* c; bool oui = false, bords = false, mesure = false, decor = false; UINT nv = 16, ns = 16; D3D11_VIEWPORT v[16]; D3D11_RECT s[16];
  Serre(Ctx* c, UINT n = 0) : c(c) {
    if (c != g_ctx || !g_pose || !g_dansCible) return; UINT tl = 0, th = 0; int nat = Nature(c, &tl, &th); if (nat == 2) return; bool gd = nat == 1 && n == 6 && tl >= 1800 && th >= 1000 && tl * 9 == th * 16; c->RSGetViewports(&nv, v); c->RSGetScissorRects(&ns, s); if (!nv) return; RTV* r = 0; c->OMGetRenderTargets(1, &r, 0); D3D11_TEXTURE2D_DESC d; bool ok = Tex(r, &d); if (r) r->Release(); if (!ok) return; if (g_bords) if (int p = hud::Prendre(c, v[0], nv, s, ns, d.Width, d.Height, n, nat, tl, th, &mesure)) { oui = bords = true; decor = gd && hud::g_menu; (void)p; if (!mesure) hud::Placer(c, false); return; }
    float k = 16.f / 9 / g_forme, o = d.Width * (1 - k) / 2; D3D11_VIEWPORT w = v[0]; w.TopLeftX = w.TopLeftX * k + o; w.Width *= k; c->RSSetViewports(1, &w); if (ns && s[0].right < 16384) { D3D11_RECT q = s[0]; q.left = (LONG)(q.left * k + o); q.right = (LONG)(q.right * k + o + .999f); c->RSSetScissorRects(1, &q); } oui = true;
    static bool dit; if (!dit) { dit = true; Journal("interface resserree au milieu (%.3f)", k); }
  }
  ~Serre() { if (!oui) return; if (bords) hud::Rendre(c); c->RSSetViewports(nv, v); if (ns) c->RSSetScissorRects(ns, s); if (decor) dessous::Poser(c, g_film); }
};
static void STDMETHODCALLTYPE DII(Env* x, UINT a, UINT b, UINT d, INT e, UINT f) { Serre s(x->c, b == 1 ? a : 0); if (s.mesure) x->c->DrawIndexedInstanced(a, b, d, e, f), hud::Placer(x->c, true); x->c->DrawIndexedInstanced(a, b, d, e, f); }
static void STDMETHODCALLTYPE DIn(Env* x, UINT a, UINT b, UINT d, UINT e) { Serre s(x->c, b == 1 ? a : 0); if (s.mesure) x->c->DrawInstanced(a, b, d, e), hud::Placer(x->c, true); x->c->DrawInstanced(a, b, d, e); }
static void STDMETHODCALLTYPE DIII(Env* x, ID3D11Buffer* a, UINT b) { Serre s(x->c); x->c->DrawIndexedInstancedIndirect(a, b); }
static void STDMETHODCALLTYPE DInI(Env* x, ID3D11Buffer* a, UINT b) { Serre s(x->c); x->c->DrawInstancedIndirect(a, b); }
static void STDMETHODCALLTYPE Dessin(Env* x, UINT n, UINT a) {  // passes plein ecran du portage : l'anticrenelage recopie l'image finale en la dessinant
  Ctx* c = x->c; oDraw(c, n, a); if (c != g_ctx || !g_actif || n != 3 || !g_rt) return; SRV* s = 0; c->PSGetShaderResources(0, 1, &s); D3D11_TEXTURE2D_DESC d; ID3D11Texture2D* t = Tex(s, &d); if (s) s->Release(); if (t && Ecran(d)) Lier(g_rt, t);
}
static void STDMETHODCALLTYPE DI(Env* x, UINT n, UINT a, INT b) {  // l'affichage : un rectangle de six sommets avec l'image du jeu
  Ctx* c = x->c; if (c != g_ctx || !g_actif || n != 6) return oDI(c, n, a, b);
  SRV* s = 0; RTV* r = 0; c->PSGetShaderResources(0, 1, &s); c->OMGetRenderTargets(1, &r, 0); D3D11_TEXTURE2D_DESC di, de; ID3D11Texture2D *i = Tex(s, &di), *e = Tex(r, &de); if (s) s->Release(); if (r) r->Release();
  if (!i || !e || !Ecran(di) || di.Width < 800 || abs((int)(di.Width * 9) - (int)(di.Height * 16)) > 32) return oDI(c, n, a, b);
  ++g_n; g_dern = Temps(); if (g_x2 && g_n > 3600) hud::Reussi(); if (i != g_image) { g_image = i; memset(g_cible, 0, sizeof g_cible); Journal("image affichee : %ux%u sur un ecran de %ux%u", di.Width, di.Height, de.Width, de.Height); } Remonter(); struct Fin { Ctx* c; float l, h; ~Fin() { Poser(c, l, h); } } fin{c, (float)de.Width, (float)de.Height}; if (!g_pose) return oDI(c, n, a, b);
  UINT nv = 16; D3D11_VIEWPORT v[16]; c->RSGetViewports(&nv, v); if (!nv) return oDI(c, n, a, b); float W = v[0].Width, H = v[0].Height, fw = (float)di.Width, fh = (float)di.Height, s0 = fminf(W / fw, H / fh), s1 = fminf(W / (fh * g_forme), H / fh), kx = fh * g_forme * s1 / (fw * s0), ky = s1 / s0;
  D3D11_VIEWPORT w = v[0]; w.Width = W * kx; w.Height = H * ky; w.TopLeftX += (W - w.Width) / 2; w.TopLeftY += (H - w.Height) / 2; c->RSSetViewports(1, &w); oDI(c, n, a, b);
  // le cadre de l'image a l'ecran, elargie
  float lw = fh * g_forme * s1, lh = fh * s1; D3D11_VIEWPORT cadre = {v[0].TopLeftX + (W - lw) / 2, v[0].TopLeftY + (H - lh) / 2, lw, lh, 0, 1}; SRV* im = 0; c->PSGetShaderResources(0, 1, &im); bool dj = dessous::Fait(); hud::Fin(c); if (im && !dj && (hud::g_menu || !hud::g_actifH)) Lueur(c, im, cadre, (float)de.Width, (float)de.Height); if (im) im->Release(); c->RSSetViewports(nv, v);
}
static HRESULT STDMETHODCALLTYPE Demander(Env* x, REFIID i, void** r) { if (!r) return E_POINTER; if (IsEqualIID(i, IID_IUnknown) || IsEqualIID(i, IID_ID3D11DeviceChild) || IsEqualIID(i, IID_ID3D11DeviceContext)) { x->c->AddRef(); *r = x; return S_OK; } return x->c->QueryInterface(i, r); }
static Ctx* Envelopper(Ctx* c) {
  static bool fait; if (!fait) { fait = true; memcpy(g_vt, g_renvois, sizeof g_vt); g_vt[0] = (void*)Demander; g_vt[12] = (void*)DI; g_vt[13] = (void*)Dessin; g_vt[20] = (void*)DII; g_vt[21] = (void*)DIn; g_vt[33] = (void*)OM; g_vt[39] = (void*)DIII; g_vt[40] = (void*)DInI; g_vt[47] = (void*)Copie; }
  Env* x = new Env; x->vt = g_vt; x->c = c; return (Ctx*)x;
}
static Ctx* Vrai(Ctx* c) { return c && *(void***)c == g_vt ? ((Env*)c)->c : c; }
// Le DLSS du portage (quand il est la) parle directement au pilote NVIDIA : lui recoit le vrai contexte.
static int(__cdecl* oDlss)(Ctx*, const void*, char*, int); static int __cdecl DlssEv(Ctx* c, const void* f, char* s, int n) { return oDlss(Vrai(c), f, s, n); }
#include "vk.inc"
static FARPROC(WINAPI* oAdr)(HMODULE, LPCSTR); static FARPROC WINAPI Adr(HMODULE m, LPCSTR n) { FARPROC r = oAdr(m, n); if (r && (ULONG_PTR)n > 0xffff && !strcmp(n, "vkGetInstanceProcAddr")) { if (!g_vk) return r; vk::oGIPA = (PFN_vkGetInstanceProcAddr)(void*)r; static bool dit; if (!dit) dit = true, Journal("vulkan accroche"); return (FARPROC)(void*)vk::hGIPA; } if (r && (ULONG_PTR)n > 0xffff && !strcmp(n, "mua3_dlss_evaluate")) { oDlss = (decltype(oDlss))(void*)r; return (FARPROC)(void*)DlssEv; } return r; }
static SRWLOCK g_vAcc = SRWLOCK_INIT; static volatile LONG g_veille; static ID3D11Device* volatile g_dev;
static DWORD WINAPI Touches2(void* fil) { for (int i = 0; i < 100; ++i) { HWND w = 0; EnumWindows(Fenetre, (LPARAM)&w); if (w && SetWindowsHookExW(WH_GETMESSAGE, Touches, 0, (DWORD)(ULONG_PTR)fil)) return Journal("touches pretes"), 0; Sleep(200); } return 0; }  // en Vulkan, on attend la fenetre du jeu
static DWORD WINAPI Veiller(void*) { for (;;) { Sleep(50); AcquireSRWLockExclusive(&g_vAcc); if (ID3D11Device* d = g_dev) Accrocher(*(void***)d, 15, (void*)PS, (void**)&oPS), Accrocher(*(void***)d, 12, (void*)hud::VS, (void**)&hud::oVS); ReleaseSRWLockExclusive(&g_vAcc); } }
static HRESULT(WINAPI* oCree)(IDXGIAdapter*, D3D_DRIVER_TYPE, HMODULE, UINT, const D3D_FEATURE_LEVEL*, UINT, UINT, const DXGI_SWAP_CHAIN_DESC*, IDXGISwapChain**, ID3D11Device**, D3D_FEATURE_LEVEL*, Ctx**);
static HRESULT WINAPI Cree(IDXGIAdapter* a, D3D_DRIVER_TYPE t, HMODULE m, UINT f, const D3D_FEATURE_LEVEL* l, UINT n, UINT sdk, const DXGI_SWAP_CHAIN_DESC* sd, IDXGISwapChain** sc, ID3D11Device** d, D3D_FEATURE_LEVEL* fl, Ctx** c) {
  HRESULT h = oCree(a, t, m, f, l, n, sdk, sd, sc, d, fl, c); if (FAILED(h) || !d || !*d || !c || !*c) return h;
  AcquireSRWLockExclusive(&g_vAcc); g_ctx = *c; g_image = 0; g_avant = 0; memset(g_lien, 0, sizeof g_lien); memset(g_cible, 0, sizeof g_cible); g_dansCible = false; Accrocher(*(void***)*d, 15, (void*)PS, (void**)&oPS); Accrocher(*(void***)*d, 12, (void*)hud::VS, (void**)&hud::oVS); g_dev = *d; ReleaseSRWLockExclusive(&g_vAcc); *c = Envelopper(*c); Journal("affichage accroche"); if (g_x2 && !hud::g_ok) hud::Essai();
  // Le portage refait son affichage quand la carte graphique l'a perdu. Si ca arrive pendant que l'interface est sur les bords, on la remet tout de suite au milieu, et elle y reste.
  static int fois; if (++fois > 1) { Journal("carte graphique perdue (%d), images x2 %d, interface sur les bords %d", fois - 1, g_x2, g_bords); if (g_bords && !g_x2) { hud::Perdu(); g_bords = false; hud::g_actifH = false; hud::g_menu = false; } else if (g_x2) hud::Perdu(); } if (!InterlockedExchange(&g_veille, 1)) { g_montre = g_compteur; SetWindowsHookExW(WH_GETMESSAGE, Touches, 0, GetCurrentThreadId()); if (HANDLE t = CreateThread(0, 0, Peindre, 0, 0, 0)) CloseHandle(t); if (HANDLE t = CreateThread(0, 0, Veiller, 0, 0, 0)) CloseHandle(t); } return h;
}

// ---------------------------------------------------------------- demarrage
static bool Importe(const char* dll, const char* nom, void* mien, void** orig) {
  auto nt = (IMAGE_NT_HEADERS64*)(g_exe + ((IMAGE_DOS_HEADER*)g_exe)->e_lfanew); auto& r = nt->OptionalHeader.DataDirectory[1]; if (!r.VirtualAddress) return false;
  for (auto i = (IMAGE_IMPORT_DESCRIPTOR*)(g_exe + r.VirtualAddress); i->Name; ++i) { if (_stricmp((char*)g_exe + i->Name, dll) || !i->OriginalFirstThunk) continue; auto n = (IMAGE_THUNK_DATA64*)(g_exe + i->OriginalFirstThunk); auto a = (void**)(g_exe + i->FirstThunk);
    for (; n->u1.AddressOfData; ++n, ++a) if (!(n->u1.Ordinal >> 63) && !strcmp((char*)((IMAGE_IMPORT_BY_NAME*)(g_exe + n->u1.AddressOfData))->Name, nom)) { DWORD v; if (!VirtualProtect(a, 8, PAGE_READWRITE, &v)) return false; *orig = *a; *a = mien; VirtualProtect(a, 8, v, &v); return true; } }
  return false;
}
static bool Contient(const char* t) {  // la version qui sait deja faire l'ultrawide a cette phrase dans ses textes
  auto nt = (IMAGE_NT_HEADERS64*)(g_exe + ((IMAGE_DOS_HEADER*)g_exe)->e_lfanew); auto s = IMAGE_FIRST_SECTION(nt); size_t l = strlen(t);
  for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) { if (memcmp(s[i].Name, ".rdata", 6)) continue; const char *p = (char*)g_exe + s[i].VirtualAddress, *f = p + s[i].Misc.VirtualSize - l; while (p < f && (p = (const char*)memchr(p, t[0], f - p))) { if (!memcmp(p, t, l)) return true; ++p; } }
  return false;
}
// A chaque image, le portage attend jusqu'a 30 ms qu'un nouvel effet soit fabrique : d'ou des chutes a 30 FPS des que quelque chose de nouveau apparait. 5 ms suffisent : l'effet arrive quelques images plus tard, sans bloquer.
static DWORD WINAPI Attente(void*) {
  auto nt = (IMAGE_NT_HEADERS64*)(g_exe + ((IMAGE_DOS_HEADER*)g_exe)->e_lfanew); auto s = IMAGE_FIRST_SECTION(nt); BYTE* t[8]; int n = 0; double t0 = Temps();
  for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) { if (!(s[i].Characteristics & IMAGE_SCN_MEM_EXECUTE)) continue; BYTE *p = g_exe + s[i].VirtualAddress + 8, *f = p + s[i].Misc.VirtualSize - 16; while (p < f && (p = (BYTE*)memchr(p, 0xC3, f - p))) { if (p[-1] == 0x80 && p[1] == 0xC9 && p[2] == 0x01 && p[-7] == 0xC7 && (p[-8] & 0xFE) == 0x48 && (p[-6] & 0xF8) == 0x80 && (p[-6] & 7) != 4) { if (n < 8) t[n] = p - 1; ++n; } ++p; } }
  if (n >= 1 && n <= 3) for (int i = 0; i < n; ++i) { DWORD o; if (VirtualProtect(t[i], 4, PAGE_EXECUTE_READWRITE, &o)) { InterlockedExchange((LONG*)t[i], 5000000); VirtualProtect(t[i], 4, o, &o); FlushInstructionCache(GetCurrentProcess(), t[i], 4); } }
  Journal("attente des nouveaux effets : %d endroit(s)%s, %.0f ms", n, n >= 1 && n <= 3 ? ", 5 ms au lieu de 30" : ", laisse tel quel", (Temps() - t0) * 1000); return 0;
}
static void Demarrer() {
  wchar_t n[1024]; GetModuleFileNameW(0, n, 1024); wchar_t* b = wcsrchr(n, L'\\'); if (!b || _wcsicmp(b + 1, L"mua3.exe")) return; *b = 0; wcscpy(g_dos, n); g_exe = (BYTE*)GetModuleHandleW(0);
  wchar_t ini[1100]; swprintf(ini, 1100, L"%ls\\mua3.ini", g_dos); auto V = [&](const wchar_t* c, int d) { return (int)GetPrivateProfileIntW(L"video", c, d, ini); }; int w = V(L"width", 1920), h = V(L"height", 1080);
  if (V(L"fullscreen", 0)) { DEVMODEW m = {}; m.dmSize = sizeof m; if (EnumDisplaySettingsW(0, ENUM_CURRENT_SETTINGS, &m) && m.dmPelsHeight) w = m.dmPelsWidth, h = m.dmPelsHeight; }
  wchar_t ma[1100]; swprintf(ma, 1100, L"%ls\\marvel-allies.ini", g_dos); auto O = [&](const wchar_t* c) { return GetPrivateProfileIntW(L"mua3", c, 1, ma) != 0; }; bool large = O(L"large"); g_compteur = O(L"compteur"); g_fr = O(L"francais"); g_vk = V(L"renderer", 0) == 1; g_bords = O(L"bords"); bool bv = g_bords; if ((g_bords || g_vk) && hud::Plante()) g_bords = false, Journal("interface : le jeu a plante la derniere fois, elle reste au milieu"); g_x2 = GetPrivateProfileIntW(L"mua3", L"x2", 0, ma) != 0; if (g_x2 && !g_vk && g_bords) g_bords = false, Journal("interface : au milieu, elle ne s'entend pas avec la generation d'images");
  if (GetEnvironmentVariableA("MUA3_ASPECT", 0, 0)) large = false; if (large && Contient("wide screen: the game draws for")) { Journal("cette version du portage fait deja l'ultrawide"); large = false; }
  if (large && (h <= 0 || w * 9 <= h * 16 + h / 4)) { Journal("ecran %dx%d : pas plus large que 16:9", w, h); large = false; } if (!large && !g_compteur && !g_vk) return; g_actif = true; if (large) g_forme = fminf((float)w / h, 32.f / 9);
  if (g_vk) {  // moteur Vulkan
    vk::g_large = large && !(bv && !g_bords); vk::g_bord = bv; g_bords = false; bool p = Importe("KERNEL32.dll", "GetProcAddress", (void*)Adr, (void**)&oAdr), m = p && vk::g_large && Importe("KERNEL32.dll", "VirtualAlloc", (void*)Alloc, (void**)&oAlloc); if (!m) vk::g_large = false; Journal("moteur Vulkan : ecran %dx%d, forme %.3f (accroche %d, memoire %d, bords %d, compteur %d)", w, h, g_forme, p, m, vk::g_bord, g_compteur);
    if (HANDLE t = CreateThread(0, 0, Touches2, (void*)(ULONG_PTR)GetCurrentThreadId(), 0, 0)) CloseHandle(t); if (HANDLE t = CreateThread(0, 0, Peindre, 0, 0, 0)) CloseHandle(t); if (HANDLE t = CreateThread(0, 0, Attente, 0, 0, 0)) CloseHandle(t); return; }
  bool a = Importe("d3d11.dll", "D3D11CreateDeviceAndSwapChain", (void*)Cree, (void**)&oCree), m = a && large && Importe("KERNEL32.dll", "VirtualAlloc", (void*)Alloc, (void**)&oAlloc); if (a) Importe("KERNEL32.dll", "GetProcAddress", (void*)Adr, (void**)&oAdr); Journal("ecran %dx%d, forme %.3f (affichage %d, memoire %d, compteur %d)", w, h, g_forme, a, m, g_compteur);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID) {
  if (r == DLL_PROCESS_DETACH && (hud::g_actifH || g_x2)) hud::Reussi(); if (r != DLL_PROCESS_ATTACH) return TRUE; g_moi = h; DisableThreadLibraryCalls(h); wchar_t p[MAX_PATH + 20]; GetSystemDirectoryW(p, MAX_PATH); wcscat(p, L"\\version.dll"); HMODULE v = LoadLibraryW(p); for (int i = 0; i < 17; ++i) r_t[i] = v ? (void*)GetProcAddress(v, kF[i]) : 0; Demarrer(); return TRUE;
}
