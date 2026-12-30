// (banc seulement) suite des dessins et des sorties d'image d'une image du jeu
namespace trace {
typedef uint32_t u; static FILE* f; static volatile int reste; static u avant[8]; static int suite; static void *g_bd, *g_rs;
static void Fin() { if (suite && f) fprintf(f, "%4d x mode %u surf %08x (pitch %u msaa %u) color %08x depth %08x dc %08x vs %x ps %x\n", suite, avant[0], avant[1], avant[1] & 0x3fff, 1u << ((avant[1] >> 16) & 3), avant[2], avant[3], avant[4], avant[5], avant[6]); suite = 0; }
static void* Dessin(void* s, void* r, u* g, u mode, void* vs, void* ps, u a, u b) {
  static int vu; if (++vu % 500 == 0) { char e[64] = {}; if (FILE* q = fopen("marvel-allies\\essai.txt", "r")) { fgets(e, 64, q); fclose(q); } static bool la; bool t = strchr(e, 'T'); if (t && !la) { f = fopen("trace.txt", "w"); reste = 3000; } la = t; }
  if (reste > 0) { u n[8] = {mode, g[0x2000], g[0x2001], g[0x2002], g[0x2200], (u)(uintptr_t)vs, (u)(uintptr_t)ps, 0}; if (!suite || memcmp(n, avant, 28)) { Fin(); memcpy(avant, n, 32); } ++suite; if ((g[0x2000] & 0x33fff) == 0x10280) { static FILE* c; static int nc; if (!c) c = fopen("const.bin", "wb"); if (c && nc < 1500) { ++nc; u h[4] = {n[5], n[6], a, b}; fwrite(h, 4, 4, c); fwrite(g + 0x4000, 4, 256, c); fwrite(g + 0x210F, 4, 6, c); if (nc == 1500) fclose(c); } } if (--reste == 0) { Fin(); fclose(f); f = 0; } }
  return ((void* (*)(void*, void*, u*, u, void*, void*, u, u))g_bd)(s, r, g, mode, vs, ps, a, b);
}
static bool Sortie(BYTE* rt, u* i, void* sm, void* tc, void* src, u* a, u* l, bool* x) {
  if (reste > 0) { Fin(); fprintf(f, "  >> sortie ctl %08x depth_edram %08x color_edram %08x bases %u %u coord %08x dest %08x len %08x\n", i[0], i[1], i[2], i[3], i[4], i[5], i[10], i[11]); }
  return ((bool (*)(BYTE*, u*, void*, void*, void*, u*, u*, bool*))g_rs)(rt, i, sm, tc, src, a, l, x);
}
static bool Dev(BYTE* m, BYTE* p, void* f, void** o, BYTE* z) { if (*p != 0xe8) return false; int32_t r; memcpy(&r, p + 1, 4); *o = p + 5 + r; BYTE j[14] = {0xff, 0x25, 0, 0, 0, 0}; memcpy(j + 6, &f, 8); memcpy(z, j, 14); r = (int32_t)(z - (p + 5)); return Poser(p + 1, (BYTE*)&r, 4); }
static DWORD WINAPI Poser1(void*) { HMODULE h; while (!(h = GetModuleHandleW(L"rexgpu-xenos.dll"))) Sleep(1); BYTE *m = (BYTE*)h, *z = Proche(m); CloseHandle(CreateThread(0, 0, [](void* q) -> DWORD { BYTE* i = (BYTE*)q + 0xfff80; BYTE o[3], v[3] = {0xb0, 1, 0xc3}; memcpy(o, i, 3); bool la = false; for (;; Sleep(300)) { char e[64] = {}; if (FILE* f = fopen("marvel-allies\\essai.txt", "r")) { fgets(e, 64, f); fclose(f); } bool s = strchr(e, 'S'); if (s != la) { la = s; Poser(i, s ? v : o, 3); } } }, m, 0, 0)); bool a = 0, b = Dev(m, m + 0x12aec9, (void*)Sortie, &g_rs, z + 16); Journal("trace : %d %d", a, b); return 0; }
}
