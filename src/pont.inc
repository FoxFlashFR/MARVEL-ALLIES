// ---------------------------------------------------------------- DLSS et FSR 3.1 avec le moteur rapide
// Le portage ne les accepte qu'avec le moteur precis : ils lisent la scene dans une copie de la memoire video de la Xbox, que seul ce moteur tient a jour.
// Le moteur rapide sait remplir cette copie (il le fait a chaque sortie d'image) : on la lui fait remplir, couleur et profondeur, juste avant que DLSS / FSR 3.1 la lise.
namespace pont {
typedef uint32_t u; static u g_pas = 1040;  // largeur de la surface ou le jeu dessine sa 3D : 1040 pour MUA 2, 640 (deux moities) pour Spider-Man
static void* (*avant)(BYTE*, u*, u*); static bool (*copier)(BYTE*, u*, void*, void*, void*, u*, u*, bool*); static volatile long scenes, rates;
// Copie deja faite d'avance pour la sortie d'image en cours : la vraie, juste apres, n'a plus a la refaire (9 copies de la scene par image devenaient 5 avec ca).
static struct { bool la; u info[12], a, l; } faite; static volatile long epargnees;
static void* Avant(BYTE* s, u* regs, u* info) {
  BYTE* rt = *(BYTE**)(s + 8); faite.la = false;
  if (s[0x29] == 1 && s[0x240] && info[11] && *(u*)(rt + 0x5ec) == 0) {
    bool prof = info[0] & 4; u e = info[prof ? 1 : 2], o = info[prof ? 3 : 4], cb = *(u*)(s + 0x22c), pb = *(u*)(s + 0x230), ms = *(u*)(s + 0x234), pf = *(u*)(s + 0x23c);
    if ((regs[0x2000] & 0x3fff) == g_pas && ((e >> 10) & 3) == ms && o == (prof ? pb : cb)) {
      void *sm = *(void**)(s + 0x18), *tc = *(void**)(s + 0x10); bool fait = false; u a = 0, l = 0;
      if (!prof) {  // sortie de la couleur : DLSS lit aussi la profondeur au meme endroit. La sortie de la profondeur, elle, se suffit.
        u c[16]; memcpy(c, info, sizeof c); u b = (pb + ((e >> 13) - o)) & 0x7ff; c[0] = (c[0] & ~7u) | 4; c[1] = (e & ~(0x7ffu << 13 | 0xfu << 24 | 1u << 28)) | 1u << 12 | b << 13 | (pf & 15) << 24; c[3] = pb;
        if (!copier(rt, c, sm, tc, 0, &a, &l, &fait) || !fait) ++rates;
      }
      a = l = 0; fait = false; if (copier(rt, info, sm, tc, 0, &a, &l, &fait) && fait) { memcpy(faite.info, info, sizeof faite.info); faite.a = a; faite.l = l; faite.la = true; } else ++rates;
      ++scenes;
    }
  }
  return avant(s, regs, info);
}
static bool Vraie(BYTE* rt, u* info, void* sm, void* tc, void* source, u* a, u* l, bool* fait) {
  bool la = faite.la; faite.la = false; if (la && !source && !memcmp(info, faite.info, sizeof faite.info)) { *a = faite.a; *l = faite.l; *fait = true; ++epargnees; return true; }
  return copier(rt, info, sm, tc, source, a, l, fait);
}
// Spider-Man : le lissage a besoin de savoir comment la camera a bouge. Dans ce jeu, chaque objet arrive avec sa matrice complete dans quatre constantes de suite (c2 a c5, ou c0 a c3), rangee en lignes ;
// l'agrandisseur l'attend en colonnes et ne reconnait pas les effets du jeu. On la lui recopie dans quatre constantes libres le temps de l'appel, et on lui dit de lire la.
static void* (*dessin)(BYTE*, void*, u*, u, void*, void*, u, u);
static bool Matrice(const float* c) {  // la 4e ligne porte la direction de la camera (longueur 1), la 3e lui est parallele, les deux premieres lui sont perpendiculaires
  const float *x = c, *y = c + 4, *z = c + 8, *w = c + 12; auto P = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }; float n = P(w, w), a = P(x, x), b = P(y, y), d = P(z, z), e = P(z, w);
  return n > 1e-6f && n < 1e6f && a > 1e-9f && b > 1e-9f && d > 1e-9f && P(x, w) * P(x, w) < 1e-4f * a * n && P(y, w) * P(y, w) < 1e-4f * b * n && P(x, y) * P(x, y) < 1e-4f * a * b && e * e > .999f * d * n;
}
static volatile long trouves, manques;
static void* Dessin(BYTE* s, void* r, u* g, u mode, void* vs, void* ps, u a, u b) {
  if ((g[0x2000] & 0x33fff) != 0x10280 || !s[0x28] || s[0x2a]) return dessin(s, r, g, mode, vs, ps, a, b);
  float *c = (float*)(g + 0x4000), *l = c + 252 * 4, garde[16]; const float* q = Matrice(c + 8) ? c + 8 : Matrice(c) ? c : 0; memcpy(garde, l, 64); if (q) ++trouves; else ++manques;
  for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) l[i * 4 + j] = q ? q[j * 4 + i] : 0; void* o = dessin(s, r, g, mode, vs, ps, a, b); memcpy(l, garde, 64);
  static uint64_t vu; uint64_t n = *(uint64_t*)(s + 0x3d8); if (n != vu && n < 100000) { vu = n; BYTE* t = *(BYTE**)(s + 0x3d0); uint64_t k = 0; for (BYTE* i = *(BYTE**)t; i != t && k <= n; i = *(BYTE**)i, ++k) if (!i[0x30]) { u v[6] = {252, 253, 254, 255, 95, 0}; memcpy(i + 0x18, v, 24); i[0x30] = 1; } }
  return o;
}
static bool Camera(BYTE* m) {
  static const BYTE v[] = {0xe8, 0x86, 0xb8, 4, 0}, w[] = {0x41, 0x80, 0x78, 0x30, 1}; BYTE *p = m + 0x100985, *z; if (memcmp(p, v, 5) || memcmp(m + 0x151eab, w, 5) || !(z = Proche(m))) return false;
  dessin = (decltype(dessin))(m + 0x14c210); BYTE j[14] = {0xff, 0x25, 0, 0, 0, 0}; void* f = (void*)&Dessin; memcpy(j + 6, &f, 8); memcpy(z, j, 14); int32_t r = (int32_t)(z - (p + 5)); return Poser(p + 1, (BYTE*)&r, 4);
}
static bool Ouvrir(BYTE* m) {
  auto nt = (IMAGE_NT_HEADERS*)(m + ((IMAGE_DOS_HEADER*)m)->e_lfanew); if (nt->FileHeader.TimeDateStamp != 0x6ae20d94 || nt->OptionalHeader.SizeOfImage < 0x158000) return false;
  static const BYTE porte[] = {0x83, 0xb8, 0xec, 5, 0, 0, 1, 0x0f, 0x85, 0xed, 3, 0, 0}, appel[] = {0x4c, 0x8d, 0x85, 0x90, 0, 0, 0, 0xe8, 0x13, 0xef, 4, 0}, cop[] = {0x55, 0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x81, 0xec, 0x28, 2, 0, 0}, av[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xec, 0x68, 1, 0, 0}, rien[6] = {0x66, 0x0f, 0x1f, 0x44, 0, 0}, vr[] = {0x48, 0x89, 0xf1, 0x4d, 0x89, 0xf0, 0x49, 0x89, 0xd9, 0xe8, 0xd2, 0xd4, 0xff, 0xff, 0x84, 0xc0};
  BYTE *p = m + 0x1470df, *a = m + 0x108711, *w = m + 0x12aec0, *z; if (memcmp(w, vr, sizeof vr) || memcmp(p, porte, sizeof porte) || memcmp(a, appel, sizeof appel) || memcmp(m + 0x1283a0, cop, sizeof cop) || memcmp(m + 0x157630, av, sizeof av) || !(z = Proche(m))) return false;
  copier = (decltype(copier))(m + 0x1283a0); avant = (decltype(avant))(m + 0x157630); BYTE j[14] = {0xff, 0x25, 0, 0, 0, 0}; void* f = (void*)&Avant; memcpy(j + 6, &f, 8); memcpy(z, j, 14); int32_t rel = (int32_t)(z - (a + 12)); f = (void*)&Vraie; memcpy(j + 6, &f, 8); memcpy(z + 16, j, 14); int32_t re2 = (int32_t)(z + 16 - (w + 14));
  return Poser(w + 10, (BYTE*)&re2, 4) && Poser(a + 8, (BYTE*)&rel, 4) && Poser(p + 7, rien, 6);
}
struct Nom { USHORT l, m; const wchar_t* s; }; struct Charge { ULONG f; const Nom *plein, *court; void* base; ULONG taille; }; static bool fait;
static void CALLBACK Vu(ULONG r, const Charge* c, void*) { if (r != 1 || fait || !c->court || c->court->l != 32 || _wcsnicmp(c->court->s, L"rexgpu-xenos.dll", 16)) return; fait = Ouvrir((BYTE*)c->base); }
static void Preparer() { auto f = (LONG(NTAPI*)(ULONG, void*, void*, void**))(void*)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "LdrRegisterDllNotification"); static void* k; if (f) f(0, (void*)&Vu, 0, &k); }
static bool Drapeau(const char* n, const char* v) { static auto F = (bool (*)(Vue*, Vue*))(void*)GetProcAddress(GetModuleHandleW(L"rexruntime.dll"), "?SetFlagByName@cvar@rex@@YA_NV?$basic_string_view@DU?$char_traits@D@std@@@std@@0@Z"); Vue a = {n, strlen(n)}, b = {v, strlen(v)}; return F && F(&a, &b); }
static void Finir(HMODULE m) { if (!fait) fait = Ouvrir((BYTE*)m); bool a = Drapeau("d3d12_dlss_pre_scene_native", "false"), b = Drapeau("d3d12_dlss_pre_scene_scale", "false"); if (fait && g_pas == 640) Journal("spiderman : camera suivie (%d)", Camera((BYTE*)m)); Journal("jeu : DLSS / FSR 3.1 avec le moteur rapide : %s (ombres %d%d)", fait ? "relie" : "impossible", a, b); }
}  // namespace pont
