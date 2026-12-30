// ---------------------------------------------------------------- succes debloque : notification style comics, a la place du petit rectangle gris du portage
// Le dialogue d'origine reste en place ; on remplace dans sa table ses deux fonctions : Push (un succes arrive, depuis le jeu) et OnDraw (dessin).
namespace succes {
struct Chaine { union { char b[16]; const char* p; }; size_t n, cap; const char* s() const { return cap > 15 ? p : b; } };  // std::string du portage
struct Info { unsigned id; Chaine nom, texte, avant, icone; unsigned image, points, drap; }; static_assert(sizeof(Info) == 152 && offsetof(Info, icone) == 0x68 && offsetof(Info, image) == 0x88, "");
static const double kDuree = 6.5; static Info g_file[16]; static int g_n; static double g_debut = -1; static CRITICAL_SECTION g_cs;
static DL* (*fDevant)(void*); static void* (*fVue)(); static void (*fImage)(DL*, ImTextureRef, V2, V2, V2, V2, ImU32); static void* (*fIcone)(void*, const Info*);
static void Copier(Chaine& c) { if (c.cap > 15) c.p = _strdup(c.p); }
static void Arrive(void*, const Info* i) {
  EnterCriticalSection(&g_cs); if (g_n < 16) { Info& f = g_file[g_n++]; memcpy(&f, i, sizeof f); Copier(f.nom); Copier(f.texte); Copier(f.avant); Copier(f.icone); } LeaveCriticalSection(&g_cs);
  Journal("jeu : succes %u affiche (%u points)", i->id, i->points);
}
static float Rebond(float x) { if (x <= 0) return 0; if (x >= 1) return 1; float c = 1.9f, y = x - 1; return 1 + (c + 1) * y * y * y + c * y * y; }  // depasse un peu puis revient
static std::string Couper(ImFont* f, float t, S s, float l) { std::string r = s; if (Mesure(f, t, s).x <= l) return r; while (r.size() > 4) { do r.pop_back(); while (!r.empty() && (r.back() & 0xC0) == 0x80); while (!r.empty() && ((r.back() & 0xC0) == 0xC0 || r.back() == ' ')) r.pop_back(); if (Mesure(f, t, (r + "...").c_str()).x <= l) break; } return r + "..."; }
static void Dessin(DL* d, float L, float H, float t, S nom, S texte, unsigned points, void* image) {
  ImFont *gr = g_titre ? g_titre : g_gras, *pe = g_gras, *co = g_corps; if (!gr || !pe || !co) return; PreparerPoint(d); float e0 = g_e, e = H / 1080 * 1.12f; if (e < .6f) e = .6f; g_e = e;
  const float fin = (float)kDuree; float sor = t > fin - .45f ? (t - (fin - .45f)) / .45f : 0, ou = Souple((t - .18f) / .38f) * (1 - Souple(sor * 1.25f)), pop = Rebond(t / .34f) * (sor > .55f ? 1 - Souple((sor - .55f) / .45f) : 1), al = 1;
  char pts[24]; sprintf(pts, "+%u G", points); nom = Tr(nom); texte = Tr(texte); float tn = 39 * e, tt = 19 * e, hp = 128 * e, ic = 92 * e, gau = 84 * e, dro = points ? 196 * e : 84 * e;
  float wn = Mesure(gr, tn, nom).x * 1.03f, wt = Mesure(co, tt, texte).x, corps = wn > wt ? wn : wt, mini = 330 * e, maxi = 700 * e; if (corps < mini) corps = mini; if (corps > maxi) corps = maxi; if (wn > corps) tn *= corps / wn;
  float W = gau + corps + dro, x = (L - W) * .5f + 20 * e, y = 62 * e, k = 26 * e, cy = y + hp * .5f, cx = x + 8 * e;
  if (ou > .01f) {  // le panneau s'ouvre depuis l'icone
    float w = W * ou; ImVec2 a(x, y), b(x + w, y + hp), p[4], q[4]; Biais(d, p, a, b, k); for (int i = 0; i < 4; ++i) q[i] = {p[i].x + 8 * e, p[i].y + 8 * e}; fConvexe(d, q, 4, C(kNoir, .55f)); fConvexe(d, p, 4, C({.055f, .042f, .085f, .97f}));
    fClip(d, {x - 4 * e, y}, {x + w - k * .5f, y + hp}, true);
    { ImVec2 r[4] = {{x + k, y}, {x + 250 * e, y}, {x + 200 * e, y + hp}, {x, y + hp}}; fConvexe(d, r, 4, C(g_acc)); Trame(d, {x + 150 * e, y}, {x + 300 * e, y + hp}, kNoir, .30f, 11 * e, 4.2f * e, true); }  // bloc rouge derriere l'icone
    Trame(d, {x + W * .55f, y}, {x + W - k * 1.05f, y + hp}, g_acc, .34f, 13 * e, 5.2f * e, true);
    { float tx = x + gau + 34 * e; Ecrit(d, gr, tn, {tx + 3 * e, y + 39 * e + 3 * e}, C(kNoir), nom); int v0 = d->VtxBuffer.Size; (void)v0; Ecrit(d, gr, tn, {tx, y + 39 * e}, C(kIvoire), nom); std::string s = Couper(co, tt, texte, corps); Ecrit(d, co, tt, {tx + 1.5f * e, y + 88 * e + 1.5f * e}, C(kNoir), s.c_str()); Ecrit(d, co, tt, {tx, y + 88 * e}, C({.90f, .87f, .93f, 1}), s.c_str()); }
    float re = (t - .75f) / .55f; if (re > 0 && re < 1) { float rx = x + W * 1.25f * re - 60 * e; ImVec2 r[4] = {{rx + 46 * e, y}, {rx + 92 * e, y}, {rx + 46 * e, y + hp}, {rx, y + hp}}; fConvexe(d, r, 4, C({1, 1, 1, 1}, .20f)); }  // reflet
    fDeclip(d); fLignes(d, p, 4, C(kNoir), ImDrawFlags_Closed, 8 * e); fLignes(d, p, 4, C(kIvoire), ImDrawFlags_Closed, 3.5f * e);
  }
  float po = points ? Rebond((t - .52f) / .30f) * (1 - Souple(sor * 2.2f)) : 0; if (po > .02f) {  // etoile des points
    ImVec2 c(x + W - 80 * e, cy + 2 * e); float r = 40 * e * po, ro = .12f * sinf(t * 2.1f); Eclat(d, {c.x + 4 * e, c.y + 4 * e}, r * 1.04f, r * 1.50f, 14, ro, C(kNoir, .8f)); Eclat(d, c, r * 1.06f, r * 1.52f, 14, ro, C(kNoir)); Eclat(d, c, r * .98f, r * 1.38f, 14, ro, C(kJaune)); float ts = 31 * e * po; ImVec2 m = Mesure(gr, ts, pts); if (m.x > r * 1.62f) { ts *= r * 1.62f / m.x; m = Mesure(gr, ts, pts); } Ecrit(d, gr, ts, {c.x - m.x * .5f, c.y - m.y * .5f}, C(kNoir), pts);
  }
  if (pop > .02f) {  // BAM derriere l'icone
    float ro = t * .22f, r = 66 * e * pop, ec = t < .45f ? 1 + .55f * (1 - t / .45f) : 1; if (t < .5f) Eclat(d, {cx, cy}, r * 1.2f * ec, r * 2.1f * ec, 16, -ro, C({1, 1, 1, 1}, .55f * (1 - t / .5f)));
    Eclat(d, {cx + 6 * e, cy + 6 * e}, r * 1.05f, r * 1.52f, 16, ro, C(kNoir, .6f)); Eclat(d, {cx, cy}, r * 1.07f, r * 1.55f, 16, ro, C(kNoir)); Eclat(d, {cx, cy}, r * 1.0f, r * 1.42f, 16, ro, C(kJaune)); Eclat(d, {cx, cy}, r * .86f, r * 1.14f, 16, ro, C({1, .55f, .08f, 1}));
    float h = ic * .5f * pop; oRectF(d, {cx - h - 6 * e, cy - h - 6 * e}, {cx + h + 6 * e, cy + h + 6 * e}, C(kNoir), 0, 0); oRectF(d, {cx - h - 3 * e, cy - h - 3 * e}, {cx + h + 3 * e, cy + h + 3 * e}, C(kIvoire), 0, 0); oRectF(d, {cx - h, cy - h}, {cx + h, cy + h}, C({.10f, .08f, .14f, 1}), 0, 0);
    if (image) fImage(d, ImTextureRef((ImTextureID)(intptr_t)image), {cx - h, cy - h}, {cx + h, cy + h}, {0, 0}, {1, 1}, 0xffffffff); else Eclat(d, {cx, cy}, h * .34f, h * .84f, 5, -1.5708f, C(kJaune));
  }
  float ti = Rebond((t - .34f) / .28f) * (1 - Souple(sor * 2)); if (ti > .02f) {  // titre qui depasse du panneau
    S s = g_fr ? "SUCCÈS DÉBLOQUÉ !" : "ACHIEVEMENT UNLOCKED!"; float ts = 33 * e * ti; TitreBD(d, gr, ts, {x + gau + 26 * e, y - ts * .50f}, s, kJaune, g_acc, 2.6f * e, al);
  }
  g_e = e0;
}
static void Tracer(BYTE* moi, ImGuiIO& io) {
  double t = fTemps(); static double essai = -1; if (g_essaiSucces && essai < 0) essai = t + 2; if (essai > 0 && t > essai) { essai = 1e18; Info i = {}; auto M = [](Chaine& c, S s) { c.n = strlen(s); if (c.n > 15) { c.cap = c.n; c.p = s; } else { c.cap = 15; strcpy(c.b, s); } }; i.id = 25; i.points = 25; i.image = g_essaiSucces; bool lg = g_essaiSucces == 2; M(i.nom, lg ? "Old Friends" : "Uncontained Aggression"); M(i.texte, lg ? "Had 10 special conversations between characters with a history while in an HQ map." : "Earned 4 Bronze Medals from Simulator Missions."); if (g_essaiSucces == 3) { M(i.nom, "Every Trick in the Book"); M(i.texte, "Completed all combat mastery goals."); i.points = 100; } M(i.avant, ""); M(i.icone, ""); Arrive(0, &i); }
  EnterCriticalSection(&g_cs); bool neuf = false; if (g_n && g_debut < 0) g_debut = t, neuf = true; if (g_n && t - g_debut >= kDuree) { memmove(g_file, g_file + 1, sizeof(Info) * --g_n); g_debut = g_n ? t : -1; neuf = g_n > 0; } bool la = g_n > 0; Info i; if (la) i = g_file[0]; LeaveCriticalSection(&g_cs);
  if (neuf) { char v[16]; if (!Opt("patch_son_succes", v, 16) || strcmp(v, "false")) JouerBruit(); }
  DL* d = fDevant(fVue()); if (d) Montrer(d, io.DisplaySize.x, io.DisplaySize.y); if (d) fin::Touche(d, io.DisplaySize.x, io.DisplaySize.y, t);
  if (la && d) Dessin(d, io.DisplaySize.x, io.DisplaySize.y, (float)(t - g_debut), i.nom.s(), i.texte.s(), i.points, fIcone(moi + 0xa8, &i));
}
static void Preparer() {
  Prendre(fDevant, IG("GetForegroundDrawList") "YAPEAUImDrawList@@PEAUImGuiViewport@@@Z"); Prendre(fImage, DW("AddImage") "QEAAXUImTextureRef@@AEBUImVec2@@111I@Z"); Prendre(fIcone, "?GetIcon@AchievementIconCache@ui@rex@@QEAAPEAVImmediateTexture@23@AEBUAchievementInfo@system@3@@Z");
  Prendre(fVue, IG("GetMainViewport") "YAPEAUImGuiViewport@@XZ"); void **v, *dessin, *arrive; Prendre(v, "??_7AchievementToastDialog@ui@rex@@6B@"); Prendre(dessin, "?OnDraw@AchievementToastDialog@ui@rex@@MEAAXAEAUImGuiIO@@@Z"); Prendre(arrive, "?Push@AchievementToastDialog@ui@rex@@UEAAXAEBUAchievementEvent@system@3@@Z");
  auto nt = (IMAGE_NT_HEADERS*)((BYTE*)g_rt + ((IMAGE_DOS_HEADER*)g_rt)->e_lfanew); if (!fDevant || !fVue || !fImage || !fIcone || !v || nt->OptionalHeader.SizeOfImage != 14069760 || v[3] != dessin || v[4] != arrive) { Journal("jeu : succes, affichage d'origine garde"); return; }
  InitializeCriticalSection(&g_cs); void *a = (void*)&Tracer, *b = (void*)&Arrive; bool ok = Poser((BYTE*)(v + 3), (BYTE*)&a, 8) && Poser((BYTE*)(v + 4), (BYTE*)&b, 8); g_dirige = ok; Journal("jeu : succes style comics (%d)", ok);
}
}  // namespace succes
