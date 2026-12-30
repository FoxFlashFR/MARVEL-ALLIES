// Tout premier lancement : la langue se choisit dans le lanceur meme, avant tout le reste. Une double page de comics (rouge a gauche, bleu a droite) couvre l'ecran ;
// manette (croix, stick, A), clavier ou souris. Une seule fois ; ensuite ca se change dans les reglages.
static int g_choixLg;  // 0 rien, 1 francais, 2 english
static void ChoixDessin(DL* d, float W, float H) {
  static double t0, tf; static int sel = 1, avant; static float s, sourisX; ImGuiIO& io = fIO(); if (!t0) { t0 = g_t; sel = g_fr ? 1 : 2; s = sel == 1 ? 1 : -1; sourisX = io.MousePos.x; }
  float u = H / 900 < W / 1500 ? H / 900 : W / 1500, pop = Souple((float)(g_t - t0 - .05) / .55f), fin = tf ? (float)(g_t - tf) / .45f : 0;
  DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
  if (!g_choixLg && g_t - t0 > .35 && pid == GetCurrentProcessId()) {
    auto T = [](int k) { return oTouche((ImGuiKey)k, false); }; bool g = T(ImGuiKey_LeftArrow) || T(ImGuiKey_GamepadDpadLeft) || T(ImGuiKey_GamepadLStickLeft) || g_padAp & 4 || g_padLx < -16000, r = T(ImGuiKey_RightArrow) || T(ImGuiKey_GamepadDpadRight) || T(ImGuiKey_GamepadLStickRight) || g_padAp & 8 || g_padLx > 16000;
    if (T(ImGuiKey_Tab)) (sel == 1 ? r : g) = true; if (g) sel = 1; if (r) sel = 2; bool clic = io.MouseClicked[0]; if (io.MousePos.x > -1e6f && (fabsf(io.MousePos.x - sourisX) > 2 || clic)) sourisX = io.MousePos.x, sel = io.MousePos.x < W * .5f + (H * .5f - io.MousePos.y) * .24f ? 1 : 2;
    if (clic || g_padAp & 0x1000 || T(ImGuiKey_GamepadFaceDown) || T(ImGuiKey_Enter) || T(ImGuiKey_KeypadEnter) || T(ImGuiKey_Space)) { g_choixLg = sel; tf = g_t; Fx(fxValider, sel == 1 ? -.5f : .5f); }
  }
  if (avant && avant != sel) Fx(fxSurvol, sel == 1 ? -.5f : .5f); avant = sel; if (fin >= 1) { g_choix = false; return; }
  s = Vers(s, sel == 1 ? 1.f : -1.f, 11); float part = fin * fin * (W * .5f + H * .2f) + (1 - pop) * W * .25f, k = H * .12f, m = W * (.5f + .055f * s);  // a la fin, les deux pages s'ecartent sur le lanceur
  static const ImVec4 fond[2] = {{.86f, .08f, .13f, 1}, {.07f, .30f, .84f, 1}}, vif[2] = {{1, .36f, .22f, 1}, {.22f, .62f, 1, 1}}; float ge = g_e; g_e = u * 1.1f;
  for (int i = 0; i < 2; ++i) {
    float f = i ? 1 - (s + 1) / 2 : (s + 1) / 2, dx = i ? part : -part; ImVec2 h(m + k + dx, 0), b(m - k + dx, H), c(i ? (m + W) * .5f + dx : m * .5f + dx, H * .54f); ImVec4 co = Mel(Mel(kNoir, fond[i], .42f), fond[i], f);
    ImVec2 p[4]; if (i) p[0] = h, p[1] = {W + dx, 0}, p[2] = {W + dx, H}, p[3] = b; else p[0] = {dx, 0}, p[1] = h, p[2] = b, p[3] = {dx, H}; fConvexe(d, p, 4, C(co));
    fClip(d, {i ? b.x : 0, 0}, {i ? W : h.x, H}, true); float R = W, rot = (float)fmod(g_t * (i ? -.06 : .06), 6.28318); for (int j = 0; j < 16; ++j) { float a = rot + j * .392699f; auto Bout = [&](float g) { float cx = cosf(g), sy = sinf(g), q = cx + 2 * k * sy / H, l = (h.x - 2 * k * c.y / H - c.x) / (fabsf(q) < 1e-4f ? 1e-4f : q); if (l <= 0 || l > R) l = R; return ImVec2(c.x + cx * l, c.y + sy * l); }; oTri(d, c, Bout(a), Bout(a + .19f), C(vif[i], .10f + .20f * f)); }
    float pas = 30 * u; Trame(d, {i ? W * .55f + dx : dx, H * .45f}, {i ? W + dx : W * .45f + dx, H}, kNoir, .20f + .10f * f, pas, 11 * u, i != 0); fDeclip(d);
  }
  { float dx = part; for (int i = fin > 0 || pop < 1 ? 1 : 0; i >= 0; --i) { float x = i ? dx : -dx; ImVec2 q[4]; float l = 13 * u; auto B = [&](float g, ImU32 c) { q[0] = {m + k - g + x, -4}; q[1] = {m + k + g + x, -4}; q[2] = {m - k + g + x, H + 4}; q[3] = {m - k - g + x, H + 4}; fConvexe(d, q, 4, c); }; B(l + 6 * u, C(kNoir)); B(l, C(kIvoire)); } }
  static const S mot[2] = {"FRAN\u00c7AIS", "ENGLISH"}, sous[2] = {"Menus et sous-titres en fran\u00e7ais", "Menus and subtitles in English"}; ImFont *ft = g_titre ? g_titre : g_gras, *fg = g_gras ? g_gras : g_corps;
  for (int i = 0; i < 2; ++i) {
    float f = i ? 1 - (s + 1) / 2 : (s + 1) / 2, dx = i ? part : -part, bat = sinf((float)g_t * 4) * f; ImVec2 c(i ? (m + W) * .5f + dx : m * .5f + dx, H * .54f); float r = (.86f + .14f * f) * u;
    if (f > .03f) { float e = Souple(f) * (1 + .02f * bat), tr = .06f * sinf((float)g_t * .8f); Eclat(d, {c.x + 9 * u, c.y + 11 * u}, 196 * u * e, 292 * u * e, 17, tr, C(kNoir, .75f)); Eclat(d, c, 196 * u * e, 292 * u * e, 17, tr, C(kJaune)); Eclat(d, c, 168 * u * e, 236 * u * e, 17, tr + .18f, C({1, .95f, .55f, 1})); }
    float t = 128 * r * (1 + .015f * bat); ImVec2 z = Mesure(ft, t, mot[i]); TitreBD(d, ft, t, {c.x - z.x * .5f, c.y - z.y * .5f}, mot[i], Mel({.80f, .78f, .84f, 1}, {1, 1, 1, 1}, f), Mel(kNoir, fond[i], f), 6.5f * r, 1);
    float ts = 24 * u; z = Mesure(fg, ts, sous[i]); float y = c.y + 306 * u; ImVec2 a(c.x - z.x * .5f - 24 * u, y - 21 * u), b(c.x + z.x * .5f + 24 * u, y + 21 * u); Pave(d, a, b, 10 * u, f > .5f ? kNoir : ImVec4(.10f, .08f, .13f, 1), Mel({.5f, .46f, .56f, 1}, kIvoire, f), 2.5f * u, 5 * u, 1, 0); Ecrit(d, fg, ts, {c.x - z.x * .5f, y - z.y * .5f}, C(Mel({.72f, .69f, .78f, 1}, {1, 1, 1, 1}, f)), sous[i]);
  }
  { float dy = -((1 - pop) * 260 + fin * 420) * u, t1 = 50 * u, t2 = 31 * u; S a = "CHOISIS TA LANGUE !", b = "CHOOSE YOUR LANGUAGE!"; ImVec2 z1 = Mesure(ft, t1, a), z2 = Mesure(ft, t2, b); float l = (z1.x > z2.x ? z1.x : z2.x) * .5f + 60 * u, x = W * .5f, y = 128 * u + dy;
    Pave(d, {x - l, y - 62 * u}, {x + l, y + 62 * u}, 26 * u, kIvoire, kNoir, 5 * u, 9 * u, 1, 0); fClip(d, {x - l + 26 * u, y - 60 * u}, {x + l - 26 * u, y + 60 * u}, true); Trame(d, {x - l, y - 60 * u}, {x + l, y + 60 * u}, {.90f, .13f, .17f, 1}, .20f, 15 * u, 5 * u, true); fDeclip(d);
    int v = d->VtxBuffer.Size; Ecrit(d, ft, t1, {x - z1.x * .5f, y - 48 * u}, C(kNoir), a); Ecrit(d, ft, t2, {x - z2.x * .5f, y + 12 * u}, C({.80f, .08f, .13f, 1}), b); Penche(d, v, y, .12f); Logo(d, {x - l - 12 * u, y}, 128 * u); }
  { float dy = ((1 - pop) * 120 + fin * 200) * u, y = H - 48 * u + dy, t = 21 * u; S n = g_padLa ? "A" : "Enter", a = "Changer / Move", b = "Valider / OK"; float fl = 15 * u, zn = Mesure(fg, t, n).x + 20 * u; if (zn < 34 * u) zn = 34 * u; ImVec2 za = Mesure(fg, t, a), zb = Mesure(fg, t, b); float l = 2 * fl + 22 * u + za.x + 40 * u + zn + 10 * u + zb.x, x = W * .5f - l * .5f;
    Pave(d, {x - 34 * u, y - 25 * u}, {x + l + 34 * u, y + 25 * u}, 12 * u, kNoir, kIvoire, 2.5f * u, 0, 1, 0); oTri(d, {x, y}, {x + fl, y - fl * .75f}, {x + fl, y + fl * .75f}, C(kJaune)); x += fl + 7 * u; oTri(d, {x, y - fl * .75f}, {x + fl, y}, {x, y + fl * .75f}, C(kJaune)); x += fl + 15 * u; Ecrit(d, fg, t, {x, y - za.y * .5f}, C(kIvoire), a); x += za.x + 40 * u;
    oRectF(d, {x, y - 17 * u}, {x + zn, y + 17 * u}, C({.45f, .85f, .30f, 1}), 17 * u, 0); Ecrit(d, fg, t, {x + (zn - Mesure(fg, t, n).x) * .5f, y - za.y * .5f}, C(kNoir), n); x += zn + 10 * u; Ecrit(d, fg, t, {x, y - zb.y * .5f}, C(kIvoire), b); }
  g_e = ge;
}
static void PremiereLangue() {
  static int etape; if (etape == 2) return; if (!etape) { char v[8]; if (g_occupe) return; if (!fDessus || GetEnvironmentVariableA("PATCH_FR_COMPTEUR", 0, 0) || Opt("langue_depart", v, 8)) { etape = 2; return; } etape = 1; g_choix = g_occupe = true; return; }
  if (g_choix) return; etape = 2; g_occupe = false; bool fr = g_choixLg == 1; const char* l = fr ? "fr" : "en";
  OptMettre("langue_depart", l); OptMettre("spider_langue", l); OptMettre("gold_langue", l); Journal("premier lancement : %s", fr ? "francais" : "english"); if (fr != g_fr) ChangerLangue(fr);
}
