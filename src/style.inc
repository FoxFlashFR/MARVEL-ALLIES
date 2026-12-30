// Style comics + traduction : remplace, dans la table d'imports du programme, les fonctions de dessin qu'il appelle.
#define IMGUI_DISABLE_OBSOLETE_FUNCTIONS
#include "tiers/imgui/imgui.h"
#include <cmath>
#include <string>
#include <map>
#include <unordered_map>
#include <vector>
#include "trad.h"
#include "polices.h"
typedef const ImVec2& V2; typedef const ImVec4& V4; typedef const char* S;
typedef ImDrawList DL;

static HMODULE g_rt;
template <class T> static void Prendre(T& f, S n) { f = (T)(void*)GetProcAddress(g_rt, n); }

// ---- fonctions d'origine
static bool (*oBegin)(S, bool*, int); static void (*oEnd)();
static bool (*oBeginChild)(S, V2, int, int); static void (*oEndChild)();
static void (*oTextU)(S, S); static void (*oText)(S, ...); static void (*oTextC)(V4, S, ...); static void (*oTextW)(S, ...);
static void (*oAddText)(DL*, V2, ImU32, S, S); static void (*oAddTextF)(DL*, ImFont*, float, V2, ImU32, S, S, float, const ImVec4*);
static ImVec2* (*oCalc)(ImVec2*, S, S, bool, float); static ImVec2* (*oCalcF)(ImFont*, ImVec2*, float, float, float, S, S, S*);
static bool (*oButton)(S, V2); static bool (*oSelect)(S, bool, int, V2); static bool (*oCombo)(S, S, int); static void (*oEndCombo)();
static bool (*oCollapse)(S, int); static bool (*oInput)(S, S, char*, size_t, int, void*, void*);
static bool (*oSliderI)(S, int*, int, int, S, int); static bool (*oSliderF)(S, float*, float, float, S, int);
static void (*oProgress)(float, V2, S); static bool (*oLink)(S); static bool (*oInvis)(S, V2, int);
static void (*oRectF)(DL*, V2, V2, ImU32, float, int); static void (*oRect)(DL*, V2, V2, ImU32, float, int, float);
static void (*oTri)(DL*, V2, V2, V2, ImU32); static void (*oCercle)(DL*, V2, float, ImU32, int);
static void (*oDegrade)(DL*, V2, V2, ImU32, ImU32, ImU32, ImU32);
static ImU32 (*oU32)(V4); static void (*oPushCol)(int, V4); static bool (*oTouche)(ImGuiKey, bool);
static ImFont* (*oFichier)(ImFontAtlas*, S, float, const ImFontConfig*, const ImWchar*);
// ---- fonctions utilisees seulement ici
static ImFont* (*fMemoire)(ImFontAtlas*, void*, int, float, const ImFontConfig*, const ImWchar*); static void* (*fCfg)(ImFontConfig*);
static ImVec2* (*fMin)(ImVec2*); static ImVec2* (*fMax)(ImVec2*); static ImVec2* (*fCurseur)(ImVec2*);
static ImGuiID (*fId)(); static bool (*fSurvol)(int); static bool (*fActif)(); static ImGuiStyle& (*fStyle)(); static ImGuiIO& (*fIO)();
static double (*fTemps)(); static DL* (*fListe)(); static ImFont* (*fPolice)(); static float (*fTaille)(); static float (*fDefil)(); static S (*fVersion)();
static void (*fConvexe)(DL*, const ImVec2*, int, ImU32); static void (*fLignes)(DL*, const ImVec2*, int, ImU32, int, float);
static void (*fClip)(DL*, V2, V2, bool); static void (*fDeclip)(DL*);
static void (*fReserve)(DL*, int, int); static void (*fUV)(DL*, V2, V2, V2, V2, ImU32); static void (*oLigne)(DL*, V2, V2, ImU32, float);
static bool (*fFocus)(); static void (*fMettreDefil)(float); static float (*fDefilMax)();
static ImVec2* (*fFenPos)(ImVec2*); static ImVec2* (*fFenTaille)(ImVec2*);

// ---------------------------------------------------------------- traduction
static bool g_fr = true;
static std::unordered_map<std::string, S> g_dico; static std::unordered_map<std::string, std::string> g_vus, g_touches;
struct Motif { std::vector<std::string> a, b; }; static std::vector<Motif> g_motifs;
static std::vector<std::string> Couper(S s) { std::vector<std::string> v; std::string t = s; size_t p = 0, q; while ((q = t.find("{}", p)) != t.npos) { v.push_back(t.substr(p, q - p)); p = q + 2; } v.push_back(t.substr(p)); return v; }
static void PreparerTrad() {
  for (auto& t : kTrad) if (strstr(t[0], "{}")) g_motifs.push_back({Couper(t[0]), Couper(t[1])}); else g_dico[t[0]] = t[1];
  for (auto& t : kTouches) g_touches[t[0]] = t[1];
}
static std::string Touches(const std::string& s, bool& ok) {  // "Shift+Up", "Semicolon or Space"
  std::string r, m; ok = false;
  for (size_t i = 0; i <= s.size();) {
    size_t sep = 1; bool fin = i == s.size(), plus = !fin && s[i] == '+', ou = !fin && !s.compare(i, 4, " or ");
    if (fin || plus || ou) { auto k = g_touches.find(m); if (k != g_touches.end()) { ok = true; r += k->second; } else { if (m.size() > 12 || m.find(' ') != m.npos) { ok = false; return s; } r += m; } m.clear(); if (ou) ok = true; if (fin) break; r += plus ? " + " : " ou "; sep = ou ? 4 : 1; i += sep; }
    else m += s[i++];
  }
  return r;
}
static std::string Trad(const std::string& s, int prof = 0) {
  auto d = g_dico.find(s); if (d != g_dico.end()) return d->second;
  if (prof < 4 && s.size() < 1200) for (auto& m : g_motifs) {
    if (s.size() < m.a[0].size() || s.compare(0, m.a[0].size(), m.a[0])) continue;
    std::vector<std::string> v; size_t p = m.a[0].size(); bool ok = true;
    for (size_t i = 1; ok && i < m.a.size(); ++i) {
      size_t q = i + 1 == m.a.size() ? (s.size() >= p + m.a[i].size() && !s.compare(s.size() - m.a[i].size(), m.a[i].size(), m.a[i]) ? s.size() - m.a[i].size() : s.npos) : s.find(m.a[i], p);
      if (q == s.npos || q == p) ok = false; else { v.push_back(s.substr(p, q - p)); p = q + m.a[i].size(); }
    }
    if (!ok) continue;
    std::string r = m.b[0]; for (size_t i = 0; i < v.size(); ++i) r += Trad(v[i], prof + 1) + m.b[i + 1];
    return r;
  }
  return s;
}
// Nom et version de l'edition (affichage seulement : la mise a jour garde la version du portage d'origine).
#define EDITION "0.3.5"
static const char kEdition[] = "MARVEL ALLIES"; static std::string g_portage;  // version du portage, lue dans l'en-tete
static void Editer(const std::string& k, std::string& r) {
  if (k.rfind("ReXGlue SDK", 0) == 0 && k.find("TRG Launcher") != k.npos) { r += g_fr ? "   \xc2\xb7   portage PC d'origine : saulob" : "   \xc2\xb7   original PC port: saulob"; return; }
  // « V0.2.0   ·   » dans l'en-tete, « 0.2.0 » dans A propos
  size_t v = !k.empty() && (k[0] == 'v' || k[0] == 'V'), b = k.find_first_not_of("0123456789.", v); if (b == k.npos) b = k.size();
  std::string n = k.substr(v, b - v); int pts = 0; for (char c : n) pts += c == '.'; if (pts != 2 || n.size() < 5 || k.find_first_not_of(" \xc2\xb7", b) != k.npos) return;
  if (v) g_portage = n; else if (n != g_portage) return;
  r = k.substr(0, v) + EDITION + k.substr(b);
}
static bool g_noter; static void Journal(const char*, ...);
static int g_quatre; static int g_selOnglet = -1;
static S SpiderDit(S s) {  // ces trois reglages passent par des reperes propres a Ultimate Alliance : on le dit au lieu de faire croire qu'ils marchent
  if (!strncmp(s, "Start directly at the title screen", 34)) return g_fr ? "Pas encore disponible pour Spider-Man : passe l'intro avec un bouton de la manette." : "Not available for Spider-Man yet: skip the intro with a button of your pad.";
  if (!strncmp(s, "Sets the game's target rendering format", 39)) return g_fr ? "Prends 21:9 pour ton écran ultrawide : on voit plus de décor sur les côtés. Les menus et les vidéos sont un peu étirés." : "Choose 21:9 for an ultrawide screen: you see more on the sides. Menus and videos are slightly stretched.";
  if (strstr(s, " FPS is the original game rate.")) return g_fr ? "Spider-Man tourne à 60 images par seconde, sa vitesse d'origine, quel que soit ce choix. Pour plus : Graphismes, « Génération d'images » x2." : "Spider-Man runs at 60 FPS, its original speed, whatever you choose. For more: Graphics, Frame generation x2.";
  return 0;
}
static S Tr(S s, S fin = 0, bool touches = false) {
  if (!s) return s; if (g_quatre == 2 && !g_selOnglet && !fin) if (S x = SpiderDit(s)) return x; std::string k = fin ? std::string(s, fin) : std::string(s);
  auto v = g_vus.find(k); if (v != g_vus.end()) return v->second.c_str();
  if (g_vus.size() > 6000) return fin ? (g_vus.clear(), Tr(k.c_str(), 0, touches)) : s;
  std::string r = k;
  if (g_fr) { r = Trad(k); if (r == k && k.size() < 48) { bool ok; std::string t = Touches(k, ok); if (ok && (touches || k.find('+') != k.npos || k.find(" or ") != k.npos)) r = t; } if (g_noter && r == k && k.size() > 2) Journal("?? %s", k.c_str()); }
  else if (k.rfind("PC PORT", 0) == 0) r = "FR EDITION" + k.substr(7); else if (k == "BY SAULOB") r = "BY FOXFLASHFR"; else if (k == "Port version") r = "Version";
  else if (k.rfind("Marvel Ultimate Alliance for Xbox 360, statically", 0) == 0) r = "MARVEL ALLIES, an edition by FoxFlashFR: launcher style, French version, graphics settings, DLSS on the fast renderer, ultrawide menus, comics achievements and frame counter. Marvel Ultimate Alliance (Xbox 360) runs natively on PC with the ReXGlue SDK. No game code or assets are included.";
  Editer(k, r);
  return (g_vus[k] = r).c_str();
}
static std::string Visible(S l) { S p = strstr(l, "##"); return p ? std::string(l, p) : std::string(l); }

// ---------------------------------------------------------------- couleurs
static ImFont *g_corps, *g_gras, *g_titre;  // Comic Neue, Bangers, Bangers en grand
static int g_jeu = 2; static ImVec4 g_acc(0.90f, 0.13f, 0.17f, 1), g_chaud(1, 0.30f, 0.26f, 1); static float g_dt = 1 / 60.f; static double g_t; static float g_e = 1;
static const ImVec4 kPrim[3] = {{0xD7 / 255.f, 0x3A / 255.f, 0x3A / 255.f, 1}, {0xC8 / 255.f, 0x9A / 255.f, 0x2B / 255.f, 1}, {0x3B / 255.f, 0x6F / 255.f, 0xB6 / 255.f, 1}};
static const ImVec4 kSurv[3] = {{0xE1 / 255.f, 0x4A / 255.f, 0x4A / 255.f, 1}, {0xD7 / 255.f, 0xAA / 255.f, 0x3A / 255.f, 1}, {0x4A / 255.f, 0x7D / 255.f, 0xC3 / 255.f, 1}};
static const ImVec4 kBord[3] = {{0xC8 / 255.f, 0x32 / 255.f, 0x32 / 255.f, 1}, {0xB6 / 255.f, 0x89 / 255.f, 0x22 / 255.f, 1}, {0x31 / 255.f, 0x5F / 255.f, 0x9C / 255.f, 1}};
static const ImVec4 kAcc[3] = {{0.11f, 0.42f, 0.95f, 1}, {0.93f, 0.62f, 0.05f, 1}, {0.90f, 0.13f, 0.17f, 1}};
static const ImVec4 kHot[3] = {{0.27f, 0.56f, 1.0f, 1}, {1.0f, 0.74f, 0.20f, 1}, {1.0f, 0.30f, 0.26f, 1}};
static const ImVec4 kMin[][2] = {
    {{0.027f, 0.039f, 0.086f, 1}, {0.045f, 0.035f, 0.060f, 1}},   // fond
    {{0.055f, 0.082f, 0.165f, 1}, {0.075f, 0.062f, 0.100f, 1}},   // panneau
    {{0.090f, 0.129f, 0.247f, 1}, {0.150f, 0.128f, 0.195f, 1}},   // bouton
    {{0.125f, 0.176f, 0.325f, 1}, {0.215f, 0.185f, 0.275f, 1}},
    {{0.153f, 0.212f, 0.384f, 1}, {0.270f, 0.235f, 0.340f, 1}},
    {{0.075f, 0.110f, 0.212f, 1}, {0.095f, 0.080f, 0.130f, 1}},   // listes
    {{0.580f, 0.659f, 0.800f, 1}, {0.780f, 0.750f, 0.830f, 1}},   // texte discret
    {{0.118f, 0.420f, 0.239f, 1}, {0.055f, 0.470f, 0.255f, 1}},   // bon
    {{0.490f, 0.318f, 0.090f, 1}, {0.700f, 0.340f, 0.040f, 1}}};  // attention
static bool Pareil(V4 a, V4 b) { return fabsf(a.x - b.x) < .004f && fabsf(a.y - b.y) < .004f && fabsf(a.z - b.z) < .004f; }
static ImVec4 Teinte(V4 c) {
  for (int i = 0; i < 3; ++i) {
    if (Pareil(c, kPrim[i])) { g_jeu = i; return {g_acc.x, g_acc.y, g_acc.z, c.w}; }
    if (Pareil(c, kSurv[i])) return {g_chaud.x, g_chaud.y, g_chaud.z, c.w};
    if (Pareil(c, kBord[i])) return {0.97f, 0.94f, 0.88f, c.w * .9f};
  }
  for (auto& m : kMin) if (Pareil(c, m[0])) return {m[1].x, m[1].y, m[1].z, c.w};
  return c;
}
static ImU32 C(V4 c, float a = 1) { auto f = [](float v) { return (ImU32)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255 + .5f); }; return f(c.x) | f(c.y) << 8 | f(c.z) << 16 | f(c.w * a) << 24; }
static ImVec4 Mel(V4 a, V4 b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t}; }
static const ImVec4 kNoir(0.02f, 0.015f, 0.03f, 1), kIvoire(0.97f, 0.94f, 0.88f, 1), kJaune(1.0f, 0.83f, 0.12f, 1), kBouton(0.150f, 0.128f, 0.195f, 1), kBoutonS(0.235f, 0.200f, 0.300f, 1);
static ImVec4 TexteSur() { return g_acc.x > .6f && g_acc.y > .5f ? kNoir : ImVec4(1, 1, 1, 1); }

// ---------------------------------------------------------------- bruitages
#include "clics.h"
static bool g_enJeu, g_dirige; static bool g_specs, g_sansSpecs, g_partir, g_sauverAvant, g_jouerApres; static void* g_regl; static double g_tJouer; static bool PrepAvantJouer(); static void PrepVite(); static bool PrepVu(); static int g_selVrai = -1; static ImVec2 g_pgA, g_pgB; static float g_pas; static void* g_ui; static void (*fPlacer)(V2); static ImVec2* (*fSouris)(ImVec2*);
static bool g_dansLanceur, g_choix; static WORD g_padAp, g_padB; static int g_padLx, g_padLy; static DL* (*fDessus)(); static void ChoixDessin(DL*, float, float); static bool g_mua3; static volatile bool g_autreJeu; static ImVec2 g_souris; static void Mua3Page(); static ImVec2 g_oA, g_oT; static float g_oP;  // onglet Ultimate Alliance 3 ouvert (mua3.inc), vraie souris ; choix de la langue au premier lancement : couvre tout et garde la main
static void Fx(int quel, float ou = 0); static unsigned g_vise, g_viseAv;  // bouton vise (souris, clavier ou manette) sur cette image et la precedente
static void Viser(unsigned id, bool oui) { if (oui && g_dansLanceur) g_vise = id; }
static float Cote() { ImVec2 a, b; fMin(&a); fMax(&b); float l = fIO().DisplaySize.x; float x = l > 1 ? (a.x + b.x) / l - 1 : 0; return x < -1 ? -1 : x > 1 ? 1 : x; }
static float g_viseOu;
// Croix ou stick : a droite on entre dans la page, a gauche on revient au menu (la navigation de base ne passe pas d'un cadre a l'autre).
static unsigned g_foyer, g_foyerAv, g_gaucheId; static int g_zone = -1, g_zoneAv = -1, g_gauche; static bool g_versCorps; static void (*fFocusIci)(int); struct Rel { ImVec2 a, b; }; static void (*fNavId)(unsigned, int, unsigned, const Rel&); static unsigned g_idSel; static Rel g_relSel; static int Zone();
static void Noter(int z = -1) { bool v = fIO().NavVisible, n = v ? fFocus() : fSurvol(0); if (n) { Viser(fId(), true); g_viseOu = Cote(); if (v) g_foyer = fId(), g_zone = z >= 0 ? z : Zone(); } }
static void Passage() {
  g_foyerAv = g_foyer; g_zoneAv = g_zone; g_foyer = 0; g_zone = -1; if (!fFocusIci || !oTouche || !fIO().NavVisible) { g_gauche = 0; return; }
  auto T = [](ImGuiKey a, ImGuiKey b, ImGuiKey c) { return oTouche(a, false) || oTouche(b, false) || oTouche(c, false); };
  if (g_zoneAv == 0 && T(ImGuiKey_RightArrow, ImGuiKey_GamepadDpadRight, ImGuiKey_GamepadLStickRight)) g_versCorps = true;
  if (g_gauche && !--g_gauche && g_foyerAv == g_gaucheId && fNavId && g_idSel && fIO().NavActive) fNavId(g_idSel, 0, 0, g_relSel);
  if (g_zoneAv == 1 && !fIO().WantTextInput && T(ImGuiKey_LeftArrow, ImGuiKey_GamepadDpadLeft, ImGuiKey_GamepadLStickLeft)) g_gauche = 2, g_gaucheId = g_foyerAv;
}
static void FinVise() { if (g_vise && g_vise != g_viseAv) Fx(fxSurvol, g_viseOu); g_viseAv = g_vise; g_vise = 0; }

// ---------------------------------------------------------------- outils de dessin
struct Anim { float s = 0, sel = 0, act = 0; bool neuf = true; }; static std::unordered_map<unsigned, Anim> g_anim;
static float Vers(float v, float but, float k) { return v + (but - v) * (1 - expf(-g_dt * k)); }
static Anim& Animer(unsigned id, bool s, bool sel, bool act) {
  Anim& a = g_anim[id]; if (a.neuf) { a.neuf = false; a.sel = sel; }
  a.s = Vers(a.s, s, 14); a.sel = Vers(a.sel, sel, 16); a.act = Vers(a.act, act, 28); return a;
}
static ImVec2 Mesure(ImFont* f, float t, S s) { ImVec2 r; oCalcF(f, &r, t, FLT_MAX, 0, s, 0, 0); return r; }
static void Biais(DL* d, ImVec2* p, ImVec2 a, ImVec2 b, float k) { p[0] = {a.x + k, a.y}; p[1] = {b.x, a.y}; p[2] = {b.x - k, b.y}; p[3] = {a.x, b.y}; }
// un point = 4 sommets, pris dans le caractere rond de la police (grand et petit modele)
static ImVec2 g_uv[2][2]; static bool g_uvOk;
static void PreparerPoint(DL* d) {
  ImFont* f[2] = {g_gras, g_titre}; g_uvOk = f[0] && f[1]; ImVec2 p; fFenPos(&p);
  for (int i = 0; g_uvOk && i < 2; ++i) { int n = d->VtxBuffer.Size; oAddTextF(d, f[i], 20, {p.x + 4, p.y + 4}, 0x01000000, "\xE2\x80\xA2", 0, 0, 0); if (d->VtxBuffer.Size != n + 4) { g_uvOk = false; break; } g_uv[i][0] = d->VtxBuffer.Data[n].uv; g_uv[i][1] = d->VtxBuffer.Data[n + 2].uv; }
}
static void Point(DL* d, ImVec2 c, float r, ImU32 k) {
  if (!g_uvOk) { oCercle(d, c, r, k, 8); return; } int i = r > 6; fReserve(d, 6, 4); fUV(d, {c.x - r, c.y - r}, {c.x + r, c.y + r}, g_uv[i][0], g_uv[i][1], k);
}
static void Trame(DL* d, ImVec2 a, ImVec2 b, V4 c, float al, float pas, float rmax, bool droite) {  // points d'imprimerie, de plus en plus gros
  float w = b.x - a.x, h = b.y - a.y; int r = 0;
  for (float y = a.y + pas * .3f; y < b.y; y += pas * .5f, ++r) for (float x = a.x + (r & 1) * pas * .5f; x < b.x; x += pas) {
    float u = droite ? (x - a.x) / w : 1 - (x - a.x) / w, v = (y - a.y) / h, k = u * .75f + v * .45f - .35f; if (k < .08f) continue;
    float q = rmax * (k > 1 ? 1 : k); if (q > .5f) Point(d, {x, y}, q, C(c, al));
  }
}
static void Pave(DL* d, ImVec2 a, ImVec2 b, float k, V4 fond, V4 bord, float ep, float ombre, float al, float trame) {
  ImVec2 p[4]; Biais(d, p, a, b, k);
  if (ombre > .2f) { ImVec2 q[4]; for (int i = 0; i < 4; ++i) q[i] = {p[i].x + ombre, p[i].y + ombre}; fConvexe(d, q, 4, C(kNoir, .85f * al)); }
  fConvexe(d, p, 4, C(fond, al));
  if (trame > .02f) { fClip(d, {a.x + k, a.y}, {b.x - k, b.y}, true); Trame(d, a, b, {1, 1, 1, 1}, .16f * trame * al, 7 * g_e, 2.7f * g_e, true); fDeclip(d); }
  if (ep > 0) fLignes(d, p, 4, C(bord, al), ImDrawFlags_Closed, ep);
}
static void Ecrit(DL* d, ImFont* f, float t, ImVec2 p, ImU32 c, S s) { oAddTextF(d, f, t, p, c, s, 0, 0, 0); }
static void Penche(DL* d, int de, float y, float k) { for (int i = de; i < d->VtxBuffer.Size; ++i) d->VtxBuffer.Data[i].pos.x += (y - d->VtxBuffer.Data[i].pos.y) * k; }
static void TitreBD(DL* d, ImFont* f, float t, ImVec2 p, S s, V4 col, V4 ombre, float cont, float al) {  // texte penche, contour noir, ombre de couleur
  int v0 = d->VtxBuffer.Size; float o = cont * 1.6f;
  Ecrit(d, f, t, {p.x + o * 1.5f, p.y + o * 1.5f}, C(ombre, al), s);
  for (int i = 0; i < 12; ++i) Ecrit(d, f, t, {p.x + cosf(i * .5236f) * cont, p.y + sinf(i * .5236f) * cont}, C(kNoir, al), s);
  Ecrit(d, f, t, p, C(col, al), s); Penche(d, v0, p.y + t * .8f, .16f);
}
static void Eclat(DL* d, ImVec2 c, float r1, float r2, int n, float rot, ImU32 col) {  // etoile "BAM"
  for (int i = 0; i < n; ++i) { float a = rot + i * 6.28318f / n, h = 3.14159f / n; oTri(d, {c.x + cosf(a - h) * r1, c.y + sinf(a - h) * r1}, {c.x + cosf(a) * r2, c.y + sinf(a) * r2}, {c.x + cosf(a + h) * r1, c.y + sinf(a + h) * r1}, col); }
  oCercle(d, c, r1 + .5f, col, n * 2);
}
static float Souple(float x) { x = x < 0 ? 0 : x > 1 ? 1 : x; x = 1 - x; return 1 - x * x * x; }

// ---------------------------------------------------------------- etats
enum { AUCUN, PAGE, ONGLET, JOUER }; static int g_ctx; static ImVec2 g_a, g_b; static bool g_surv, g_act; static unsigned g_id;
enum { ENF_AUTRE, ENF_COTE, ENF_CONTENU, ENF_CORPS }; static std::vector<int> g_pile; static int g_titreN;
static bool g_pSel; static ImVec2 g_mA, g_mB, g_cA, g_cB; static bool g_mOk, g_mTrace;
static double g_tPage = -9; static std::string g_page; static int g_v0; static float g_visu = 0; static bool g_occupe;
static double g_tOuv; static unsigned g_idOuv; static int g_imgOuv; static int g_img;

// ---------------------------------------------------------------- manette (en plus de la navigation du lanceur : croix, stick, A, B, Start)
struct XPad { DWORD paquet; WORD b; BYTE lt, rt; SHORT lx, ly, rx, ry; };
static bool g_padLa, g_padActif; static int g_padPage, g_padOnglet, g_nPage, g_nOnglet, g_selPage = -1, g_nbPages = 8, g_nbOnglets = 3; static float g_padDefil; static bool g_padSauver, g_padA; static int g_cible = -1, g_padSuiv; static unsigned g_idQuitter; static void (*fNavCurseur)(bool); static bool (*fPopup)(S, int); static bool g_gros, g_versGros, g_jouerOk = true;  // gros bouton de la page Jouer
static bool PageJouer() { return g_selPage == 0 && !g_specs && fPlacer; }
static bool AppuiA() { if (g_choix || g_mua3) return false; if (!g_padA && !oTouche(ImGuiKey_GamepadFaceDown, false)) return false; DWORD p = 0; GetWindowThreadProcessId(GetForegroundWindow(), &p); return p == GetCurrentProcessId() && !(fPopup && fPopup("", 1 << 10 | 1 << 11)) && !fIO().WantTextInput; }
static float g_fois = 1;  // LB/RB : page visee ; la derniere est « Quitter »
static void Manette() {
  static DWORD(WINAPI * lire)(DWORD, XPad*); static bool cherche; static DWORD proch; static WORD av; static bool avL, avR;
  if (!cherche) { cherche = true; HMODULE m = LoadLibraryW(L"xinput1_4.dll"); if (!m) m = LoadLibraryW(L"xinput9_1_0.dll"); if (m) lire = (DWORD(WINAPI*)(DWORD, XPad*))(void*)GetProcAddress(m, "XInputGetState"); }
  g_padAp = g_padB = 0; g_padLx = g_padLy = 0; g_padPage = g_padOnglet = 0; g_padDefil = 0; g_padSauver = g_padA = false; ImGuiIO& io = fIO(); bool bouge = false;
  if (g_autreJeu) { av = 0xffff; avL = avR = true; return; }  // un autre programme est en train de jouer : la manette est a lui
  if (!lire || (!g_padLa && GetTickCount() < proch)) return;
  XPad t = {}, x; bool la = false; for (DWORD i = 0; i < 4; ++i) if (!lire(i, &x)) { la = true; t.b |= x.b; if (x.lt > t.lt) t.lt = x.lt; if (x.rt > t.rt) t.rt = x.rt; if (abs(x.ry) > abs(t.ry)) t.ry = x.ry; if (abs(x.lx) + abs(x.ly) > 16000) bouge = true; if (abs(x.lx) > abs(g_padLx)) g_padLx = x.lx; if (abs(x.ly) > abs(g_padLy)) g_padLy = x.ly; }
  g_padLa = la; if (!la) { proch = GetTickCount() + 2000; av = 0; g_padActif = false; return; }
  WORD ap = t.b & ~av; av = t.b; g_padAp = ap; g_padB = t.b; bool L = t.lt > 120, R = t.rt > 120; if (ap & 0x100) g_padPage = -1; if (ap & 0x200) g_padPage = 1; if (L && !avL) g_padOnglet = -1; if (R && !avR) g_padOnglet = 1; if (ap & 0x20) g_padSauver = true; if (ap & 0x1000) g_padA = true; if (ap & 0x2000) Fx(fxRetour); avL = L; avR = R;
  if (abs(t.ry) > 9000) g_padDefil = -t.ry / 32767.f; if (t.b || L || R || g_padDefil || bouge) g_padActif = true; else if (fabsf(io.MouseDelta.x) + fabsf(io.MouseDelta.y) > 3) g_padActif = false;
  if (g_choix) g_padPage = g_padOnglet = 0, g_padDefil = 0, g_padSauver = g_padA = false;
  if (g_mua3) g_padPage = 0, g_padDefil = 0, g_padSauver = g_padA = false;
}
static void ClipLarge(DL* d) { ImVec4 c = d->_ClipRectStack.Data[d->_ClipRectStack.Size - 1]; fClip(d, {c.x - 11 * g_e, c.y}, {c.z + 8 * g_e, c.w}, false); }  // laisse depasser les bords inclines
static bool FocusNav() { return fIO().NavVisible && fFocus(); }
static void Cadre(DL* d, ImVec2 a, ImVec2 b, float k) { float g = (5 + 2 * sinf((float)g_t * 7)) * g_e; ImVec2 p[4]; Biais(d, p, {a.x - g, a.y - g}, {b.x + g, b.y + g}, k); fLignes(d, p, 4, C(kJaune), ImDrawFlags_Closed, 3 * g_e); }
static void Bouton(DL* d, float& x, float y, S n, V4 col, S txt) {  // pastille de bouton + legende
  float t = 14 * g_e, h = 20 * g_e; ImVec2 m = Mesure(g_gras, t, n); float l = m.x + 12 * g_e; if (l < h) l = h; oRectF(d, {x, y}, {x + l, y + h}, C(kNoir), h * .5f, 0); oRectF(d, {x + 1.5f * g_e, y + 1.5f * g_e}, {x + l - 1.5f * g_e, y + h - 1.5f * g_e}, C(col), h * .5f, 0);
  Ecrit(d, g_gras, t, {x + (l - m.x) * .5f, y + (h - m.y) * .5f}, C(kNoir), n); x += l + 6 * g_e; S u = Tr(txt); Ecrit(d, g_corps, t, {x, y + h * .5f - t * .5f}, C(kIvoire), u); x += Mesure(g_corps, t, u).x + 16 * g_e;
}

static void Fond(DL* d, ImVec2 a, ImVec2 b) {
  float s = g_e, w = b.x - a.x, h = b.y - a.y; double t = g_t;
  ImVec4 f1 = Mel(kNoir, g_acc, .10f), f2 = Mel(kNoir, g_acc, .34f), f3(0.05f, 0.04f, 0.075f, 1);
  oDegrade(d, a, b, C(f3), C(f1), C(f2), C(f1));
  ImVec2 c(a.x + w * .82f, a.y + h * .62f); float r = w * 1.1f, rot = (float)fmod(t * .035, 6.28318);  // rayons qui tournent doucement
  for (int i = 0; i < 18; ++i) { float g = rot + i * 6.28318f / 18; oTri(d, c, {c.x + cosf(g) * r, c.y + sinf(g) * r}, {c.x + cosf(g + .16f) * r, c.y + sinf(g + .16f) * r}, C(g_acc, .085f)); }
  float pas = 24 * s, m = sqrtf(w * h / 1500); if (pas < m) pas = m; float gl = (float)fmod(t * 9 * s, pas); int l = 0;  // trame qui glisse
  for (float y = a.y - pas + gl; y < b.y + pas; y += pas * .5f, ++l) for (float x = a.x - pas + gl + (l & 1) * pas * .5f; x < b.x + pas; x += pas) {
    float u = (x - a.x) / w, v = (y - a.y) / h, k = (u * .8f + v * .7f) - .55f + .10f * sinf((float)t * .7f + u * 5 + v * 3); if (k < .06f) continue;
    float q = pas * .30f * (k > 1 ? 1 : k); if (q > .7f) Point(d, {x, y}, q, C(g_acc, .30f));
  }
}

// ---------------------------------------------------------------- remplacements
static void Suivre(); static void SonImage(); static void SonJeuLance(); static void SonBas(ImVec2, float); static ImVec2 g_quitter; static float g_basFin;
static bool hBegin(S n, bool* o, int f) {
  if (g_choix && !strcmp(n, "##trg_launcher")) f |= ImGuiWindowFlags_NoInputs; if (!strcmp(n, "##trg_launcher")) g_souris = fIO().MousePos; if (g_mua3 && !strcmp(n, "##trg_launcher")) { f |= ImGuiWindowFlags_NoNav; if (g_oT.y > 0 && g_souris.y > g_oA.y + g_oT.y) fIO().MousePos = {-FLT_MAX, -FLT_MAX}; } bool r = oBegin(n, o, f); g_dansLanceur = !strcmp(n, "##trg_launcher"); if (!g_dansLanceur) return r;
  ImGuiIO& io = fIO(); g_dt = io.DeltaTime > .1f ? .1f : io.DeltaTime; g_t = fTemps(); g_e = fTaille() / 18.f; g_pile.clear(); g_ctx = AUCUN; g_mTrace = false; ++g_img; FinVise(); Passage(); SonImage(); g_quitter = {0, 0}; g_basFin = 0; g_nPage = g_nOnglet = 0; Manette(); if (g_padSuiv) g_padPage = g_padSuiv, g_padSuiv = 0; { int cur = g_idQuitter && g_foyerAv == g_idQuitter && fIO().NavVisible ? g_nbPages : g_selPage, t = g_nbPages + (g_sansSpecs ? 0 : 1); g_cible = g_padPage && g_selPage >= 0 ? (cur + g_padPage + t) % t : -1; } Suivre(); if (g_anim.size() > 3000) g_anim.clear();
  g_acc = Mel(g_acc, g_mua3 ? ImVec4(.52f, .20f, .86f, 1) : kAcc[g_jeu], 1 - expf(-g_dt * 7)); g_chaud = Mel(g_chaud, g_mua3 ? ImVec4(.76f, .45f, 1, 1) : kHot[g_jeu], 1 - expf(-g_dt * 7));
  ImGuiStyle& s = fStyle(); for (auto& c : s.Colors) c = Teinte(c);
  s.FrameRounding = s.PopupRounding = s.ChildRounding = s.GrabRounding = 0; s.ScrollbarRounding = 0; s.PopupBorderSize = 2 * g_e; s.FrameBorderSize = 0; s.GrabMinSize = 18 * g_e;
  s.Colors[ImGuiCol_Border] = kIvoire; s.Colors[ImGuiCol_ScrollbarGrab] = g_acc; s.Colors[ImGuiCol_ScrollbarGrabHovered] = s.Colors[ImGuiCol_ScrollbarGrabActive] = g_chaud;
  s.Colors[ImGuiCol_HeaderHovered] = {g_acc.x, g_acc.y, g_acc.z, .55f}; s.Colors[ImGuiCol_HeaderActive] = g_acc; s.Colors[ImGuiCol_NavCursor] = kJaune; s.Colors[ImGuiCol_Separator] = s.Colors[ImGuiCol_TableBorderLight] = {1, 1, 1, .10f};
  ImVec2 p, t; fFenPos(&p); fFenTaille(&t); PreparerPoint(fListe()); Fond(fListe(), p, {p.x + t.x, p.y + t.y});
  return r;
}
static void Logo(DL*, ImVec2, float); static bool g_essai; static void Compteur(DL*, float, float); static void hEnd() { g_ctx = AUCUN; if (g_essai && g_dansLanceur) { ImGuiIO& io = fIO(); Compteur(fListe(), io.DisplaySize.x, io.DisplaySize.y); } if (g_dansLanceur) Logo(fListe(), {fIO().DisplaySize.x - 60 * g_e, 42 * g_e}, 84 * g_e); if (g_dansLanceur && g_quitter.x > 0) SonBas(g_quitter, g_basFin); if (g_dansLanceur) fIO().MousePos = g_souris; if (g_dansLanceur && g_mua3 && g_oT.y > 0) Mua3Page(); if (g_dansLanceur && g_choix) ChoixDessin(fDessus(), fIO().DisplaySize.x, fIO().DisplaySize.y); g_dansLanceur = false; oEnd(); }

static float g_esp;
static bool hBeginChild(S n, V2 taille, int cf, int wf) {
  int e = !strcmp(n, "##sidebar") ? ENF_COTE : !strcmp(n, "##content") ? ENF_CONTENU : !strcmp(n, "##page_body") ? ENF_CORPS : ENF_AUTRE; g_ctx = AUCUN; g_pile.push_back(e);
  if (!g_dansLanceur) return oBeginChild(n, taille, cf, wf);
  if (g_choix || g_mua3) wf |= ImGuiWindowFlags_NoInputs; if (e != ENF_AUTRE) cf |= ImGuiChildFlags_NavFlattened;  // la manette passe librement d'un cadre a l'autre
  if (e == ENF_COTE || e == ENF_CONTENU) {
    ImVec2 p; fCurseur(&p); ImVec2 q(p.x + taille.x, p.y + taille.y); DL* d = fListe(); float o = 6 * g_e;
    oRectF(d, {p.x + o, p.y + o}, {q.x + o, q.y + o}, C(kNoir, .8f), 0, 0); oRectF(d, p, q, C({0.062f, 0.050f, 0.085f, .95f}), 0, 0);
    fClip(d, p, q, true); Trame(d, {q.x - 240 * g_e, q.y - 170 * g_e}, q, g_acc, .20f, 13 * g_e, 4.6f * g_e, true); fDeclip(d);
    oRect(d, p, q, C(kIvoire), 0, 0, 3 * g_e); if (e == ENF_CONTENU) g_titreN = 0, g_cA = p, g_cB = q;
    ImGuiStyle& s = fStyle(); ImVec4 a = s.Colors[ImGuiCol_ChildBg], b = s.Colors[ImGuiCol_Border]; s.Colors[ImGuiCol_ChildBg].w = 0; s.Colors[ImGuiCol_Border].w = 0;
    bool r = oBeginChild(n, taille, cf, wf); s.Colors[ImGuiCol_ChildBg] = a; s.Colors[ImGuiCol_Border] = b;
    if (e == ENF_COTE) { g_esp = s.ItemSpacing.y; float v = ((taille.y - 20 * g_e) / 10 - 48 * g_e) * .5f; s.ItemSpacing.y = v < 0 ? 0 : v > g_esp ? g_esp : v; }  // les 8 pages tiennent toujours
    return r;
  }
  bool r = oBeginChild(n, taille, cf, wf); if (e == ENF_CORPS) { g_v0 = fListe()->VtxBuffer.Size; if (g_versCorps) { g_versCorps = false; if (PageJouer()) g_versGros = true; else fFocusIci(0); } } return r;
}
// Logo du lanceur : ajoute a la planche des polices, dessine en haut a droite.
static int (*fRectAjout)(ImFontAtlas*, int, int, ImFontAtlasRect*); static bool (*fRectLire)(const ImFontAtlas*, int, ImFontAtlasRect*); static void (*fImg)(DL*, ImTextureRef, V2, V2, V2, V2, ImU32); static HMODULE g_mod;
static int g_logo = -1;
static void LogoAjouter(ImFontAtlas* a) {  // avec les polices, avant que la planche parte a la carte graphique
  if (g_logo >= 0 || g_enJeu || !a || !fRectAjout || !fRectLire) return; ImFontAtlasRect r; const int N = 160; HRSRC h = FindResourceW(g_mod, L"LOGO", (LPCWSTR)RT_RCDATA); const BYTE* p = h ? (const BYTE*)LockResource(LoadResource(g_mod, h)) : 0; if (!p) return;
  int id = fRectAjout(a, N, N, &r); if (id < 0 || !fRectLire(a, id, &r) || !a->TexData || a->TexData->BytesPerPixel != 4 || r.w != N || r.h != N) return; ImTextureData* x = a->TexData; for (int y = 0; y < N; ++y) memcpy(x->Pixels + ((size_t)(r.y + y) * x->Width + r.x) * 4, p + y * N * 4, N * 4); g_logo = id;
}
static void Logo(DL* d, ImVec2 c, float t) {
  ImFontAtlas* a = fIO().Fonts; ImFontAtlasRect r; if (g_logo < 0 || !fImg || !a || !fRectLire(a, g_logo, &r)) return; float k = Souple((float)(g_t - .15) / .45f) * (1 + .018f * sinf((float)g_t * 2.2f)); t *= .5f * k; fImg(d, a->TexRef, {c.x - t, c.y - t}, {c.x + t, c.y + t}, r.uv0, r.uv1, 0xffffffff);
}
static bool Vise(); static void OngletSpecs(); static void DessinerPage(DL*, S); static void DessinerJouer(DL*, bool);
static void GrosJouer() {  // en bas de la page Jouer ; celui du coin est masque pendant ce temps
  ImVec2 o, p, t; fCurseur(&o); fFenPos(&p); fFenTaille(&t); float e = g_e, w = 560 * e, h = 128 * e, l = t.x - 80 * e; if (w > l) w = l; fPlacer({p.x + (t.x - w) * .5f, o.y + 46 * e});
  bool vers = g_versGros; if (vers) g_versGros = false, fFocusIci(0);
  ImVec4& nc = fStyle().Colors[ImGuiCol_NavCursor]; ImVec4 sv = nc; nc.w = 0; bool r = oInvis("##gros_jouer", {w, h}, ImGuiButtonFlags_EnableNav); nc = sv; fMin(&g_a); fMax(&g_b); g_surv = fSurvol(0) || FocusNav(); g_act = fActif(); g_id = fId(); Noter(1);
  if (!r && AppuiA() && g_t > 1 && (FocusNav() ? !g_act : !fIO().NavVisible)) r = true;
  if (r && !g_occupe && !g_jouerApres) g_gros = true;
  DL* d = fListe(); g_fois = 2.1f; DessinerJouer(d, g_jouerOk); g_fois = 1; if (FocusNav()) Cadre(d, {g_a.x + 4 * e, g_a.y - 4 * e}, {g_b.x - 4 * e, g_b.y + 4 * e}, 32 * e);
  fPlacer({o.x, g_b.y + 34 * e}); ImVec2 z(1, 1); oInvis("##gros_fin", z, 0);
}
static void hEndChild() {
  int e = g_pile.empty() ? ENF_AUTRE : g_pile.back(); if (!g_pile.empty()) g_pile.pop_back(); g_ctx = AUCUN;
  if (g_dansLanceur && e == ENF_COTE) { if (g_nPage && fPlacer && g_pas > 0 && !g_sansSpecs) OngletSpecs(); g_nbPages = g_nPage; fStyle().ItemSpacing.y = g_esp; }
  if (g_dansLanceur && e == ENF_CORPS && PageJouer()) GrosJouer(); g_versGros = false;
  if (g_dansLanceur && e == ENF_CORPS && g_padDefil) { float v = fDefil() + g_padDefil * 1100 * g_e * g_dt, m = fDefilMax(); fMettreDefil(v < 0 ? 0 : v > m ? m : v); }
  if (g_dansLanceur && e == ENF_CORPS) {  // les lignes arrivent en cascade, et le defilement est amorti
    DL* d = fListe(); ImVec2 p, t; fFenPos(&p); fFenTaille(&t); double age = g_t - g_tPage; float reel = fDefil(); if (age < .05) g_visu = reel; g_visu = Vers(g_visu, reel, 17);
    float dec = reel - g_visu, lim = 140 * g_e; if (dec > lim) dec = lim, g_visu = reel - lim; if (dec < -lim) dec = -lim, g_visu = reel + lim; if (fabsf(dec) < .4f) dec = 0;
    bool ent = age < .75; ImDrawVert* v = d->VtxBuffer.Data;
    if (ent || dec) for (int i = g_v0; i < d->VtxBuffer.Size; ++i) {
      if (ent) { float r = (v[i].pos.y - p.y) / (t.y > 1 ? t.y : 1); r = r < 0 ? 0 : r > 1 ? 1 : r; float k = Souple((float)(age - r * .32) / .34f); v[i].pos.x += (1 - k) * 90 * g_e; v[i].col = (v[i].col & 0xffffff) | (ImU32)((v[i].col >> 24) * k) << 24; }
      v[i].pos.y += dec;
    }
  }
  oEndChild();
}

static void Retenir() { ImVec2 p; fFenPos(&p); g_idSel = g_id; g_relSel = {{g_a.x - p.x, g_a.y - p.y}, {g_b.x - p.x, g_b.y - p.y}}; }
// Une page visee par LB/RB s'ouvre ; si la croix etait sur le menu, le cadre jaune suit.
static bool Vise() { g_cible = -1; if (g_zoneAv == 0 && fNavId && fIO().NavActive) { ImVec2 p; fFenPos(&p); fNavId(g_id, 0, 0, {{g_a.x - p.x, g_a.y - p.y}, {g_b.x - p.x, g_b.y - p.y}}); } return true; }
static void OngletSpecs() {  // neuvieme page, sous « A propos »
  ImVec2 t(g_pgB.x - g_pgA.x, g_pgB.y - g_pgA.y); fPlacer({g_pgA.x, g_pgA.y + g_pas}); ImVec4& nc = fStyle().Colors[ImGuiCol_NavCursor]; ImVec4 sv = nc; nc.w = 0; bool r = oInvis("##page_specs", t, ImGuiButtonFlags_EnableNav); nc = sv; int i = g_nPage++;
  fMin(&g_a); fMax(&g_b); g_surv = fSurvol(0); g_act = fActif(); g_id = fId(); if (i == g_cible) r = Vise();
  if (g_specs) Retenir(); Noter(0); if (r) { g_specs = true; Fx(fxPage, -.4f); } if (g_specs) g_selPage = i; g_pSel = g_specs; if (FocusNav()) Cadre(fListe(), g_a, g_b, 9 * g_e); DessinerPage(fListe(), Tr("My specs"));
  // Quitter, tout en bas du menu : appuie pour nous sur le vrai bouton du lanceur
  float y = g_pgA.y + 2 * g_pas; fPlacer({g_pgA.x, y}); nc.w = 0; r = oInvis("##page_quitter", t, ImGuiButtonFlags_EnableNav); nc = sv; fMin(&g_a); fMax(&g_b); g_surv = fSurvol(0); g_act = fActif(); g_id = g_idQuitter = fId(); g_pSel = false;
  if (g_cible == g_nPage) { g_cible = -1; if (fNavId && fNavCurseur && fIO().NavActive) { g_zoneAv = 0; Vise(); fNavCurseur(true); } }  // choisi par LB/RB, mais il faut A pour confirmer
  Noter(0); if (r || (g_padA && FocusNav())) g_partir = true; if (FocusNav()) Cadre(fListe(), g_a, g_b, 9 * g_e);
  DL* d = fListe(); float m = g_a.y - (g_pas - t.y) * .5f; oLigne(d, {g_a.x + 8 * g_e, m}, {g_b.x - 8 * g_e, m}, C(kIvoire, .22f), 1.5f * g_e); DessinerPage(d, Tr("Quit")); ImVec2 c(g_b.x - 24 * g_e, (g_a.y + g_b.y) * .5f); float q = 6 * g_e; ImU32 k = C(g_surv ? kJaune : g_chaud); oLigne(d, {c.x - q, c.y - q}, {c.x + q, c.y + q}, k, 3 * g_e); oLigne(d, {c.x + q, c.y - q}, {c.x - q, c.y + q}, k, 3 * g_e);
}
static int Zone() { for (int e : g_pile) if (e == ENF_COTE) return 0; else if (e == ENF_CORPS) return 1; return 2; }
static bool Dedans(int e) { return !g_pile.empty() && g_pile.back() == e; }
static void hTextU(S s, S f) {
  if (g_dansLanceur && Dedans(ENF_CONTENU) && g_titreN == 0) {  // titre de page dans une case de recit jaune
    g_titreN = 1; if (g_specs) s = "My specs", f = 0; std::string k(s); k += (char)('0' + g_jeu); if (k != g_page) { g_page = k; g_tPage = g_t; g_visu = 0; }
    S t = Tr(s); std::string maj = t; ImGuiStyle& st = fStyle(); ImVec4 c = st.Colors[ImGuiCol_Text]; st.Colors[ImGuiCol_Text].w = 0; oTextU(t, 0); st.Colors[ImGuiCol_Text] = c;
    ImVec2 a, b; fMin(&a); fMax(&b); float k2 = Souple((float)(g_t - g_tPage) / .30f), h = b.y - a.y; ImFont* fo = g_titre ? g_titre : g_gras; float ta = h * 1.16f; ImVec2 m = Mesure(fo, ta, t);
    DL* d = fListe(); float y = a.y - h * .20f, x = a.x - 6 * g_e; ImVec2 q(x + (m.x + 34 * g_e) * (0.55f + .45f * k2), y + h * 1.34f);
    Pave(d, {x, y}, q, 8 * g_e, kJaune, kNoir, 2.5f * g_e, 5 * g_e, 1, 0); int v0 = d->VtxBuffer.Size; Ecrit(d, fo, ta, {x + 16 * g_e, y + (h * 1.34f - m.y) * .5f + h * .07f}, C(kNoir, k2), t); Penche(d, v0, y + h * .6f, .12f); return;
  }
  if (g_dansLanceur && g_specs && g_titreN == 1 && Dedans(ENF_CONTENU)) { oTextU(Tr("The parts of your PC, live. Nothing leaves your computer."), 0); return; }
  S t = Tr(s, f); oTextU(t, 0);
}
static void hText(S f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); oTextU(Tr(b), 0); }
static void hTextC(V4 c, S f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); oTextC(g_dansLanceur ? Teinte(c) : c, "%s", Tr(b)); }
static void hTextW(S f, ...) { char b[2048]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); oTextW("%s", Tr(b)); }
static ImVec2* hCalc(ImVec2* r, S s, S f, bool h, float w) { return oCalc(r, Tr(s, f), 0, h, w); }
static ImVec2* hCalcF(ImFont* p, ImVec2* r, float t, float m, float w, S s, S f, S* reste) { if (reste) return oCalcF(p, r, t, m, w, s, f, reste); return oCalcF(p, r, t, m, w, Tr(s, f), 0, 0); }

static void DessinerPage(DL* d, S t) {
  Anim& a = Animer(g_id, g_surv, g_pSel, g_act); float h = g_b.y - g_a.y, ta = fTaille() * 1.14f, k = 9 * g_e;
  if (g_pSel) { if (!g_mOk) g_mA = g_a, g_mB = g_b, g_mOk = true; float v = 1 - expf(-g_dt * 18); g_mA = {g_mA.x + (g_a.x - g_mA.x) * v, g_mA.y + (g_a.y - g_mA.y) * v}; g_mB = {g_b.x, g_mA.y + h}; }
  if (a.s > .01f && a.sel < .5f) Pave(d, {g_a.x, g_a.y + 3 * g_e}, {g_a.x + (g_b.x - g_a.x) * (.25f + .75f * a.s), g_b.y - 3 * g_e}, k, {1, 1, 1, .10f * a.s}, kIvoire, 0, 0, 1, 0);
  ImVec2 m = Mesure(g_gras, ta, t); float place = g_b.x - g_a.x - 30 * g_e; if (m.x > place) ta *= place / m.x, m = Mesure(g_gras, ta, t);
  int v0 = d->VtxBuffer.Size; Ecrit(d, g_gras, ta, {g_a.x + (18 + 7 * a.s * (1 - a.sel) + 6 * a.sel) * g_e, g_a.y + (h - m.y) * .5f}, C(Mel(kIvoire, TexteSur(), a.sel)), t); Penche(d, v0, g_a.y + h * .5f, .10f * a.sel);
}
static void Marqueur(DL* d) { if (!g_mOk || g_mTrace) return; g_mTrace = true; Pave(d, {g_mA.x - 2 * g_e, g_mA.y}, {g_mB.x + 2 * g_e, g_mB.y}, 9 * g_e, g_acc, kIvoire, 2.5f * g_e, 4 * g_e, 1, 1); }
// Explosion tout autour du bouton : des pointes posees sur son contour (parallelogramme), qui tournent lentement.
static void Couronne(DL* d, ImVec2 a, ImVec2 b, float k, int n, float tour, float l, ImU32 col) {
  float hw = (b.x - a.x) * .5f, hh = (b.y - a.y) * .5f, cx = a.x + hw, cy = a.y + hh, per = 4 * (hw + hh);
  auto pt = [&](float s, float dehors) {
    s = fmodf(s, per); if (s < 0) s += per; float x, y;
    if (s < 2 * hw) x = s - hw, y = -hh; else if ((s -= 2 * hw) < 2 * hh) x = hw, y = s - hh; else if ((s -= 2 * hh) < 2 * hw) x = hw - s, y = hh; else x = -hw, y = hh - (s - 2 * hw);
    float nx = powf(fabsf(x / hw), 7) * (x < 0 ? -1 : 1) + .75f * x / hw, ny = powf(fabsf(y / hh), 7) * (y < 0 ? -1 : 1), m = sqrtf(nx * nx + ny * ny); if (m < .01f) m = 1;
    float lean = -y / hh * k * .5f; float bx = x > 0 ? x - k * .5f : x + k * .5f; if (fabsf(x) < hw - k) bx = x; return ImVec2(cx + bx + lean + nx * dehors * (dehors > 0 ? (x < 0 ? .62f : .85f) : 1 / m), cy + y + ny * dehors / (dehors > 0 ? 1 : m));
  };
  float w = per / n; for (int i = 0; i < n; ++i) { float s = (i + tour) * w, e = l * (i & 1 ? 1.f : .68f); oTri(d, pt(s - w * .62f, -5 * g_e), pt(s, e), pt(s + w * .62f, -5 * g_e), col); }
}
static void DessinerJouer(DL* d, bool ok) {
  const float g_e0 = ::g_e, g_e = g_e0 * g_fois;
  Anim& a = Animer(g_id, g_surv, false, g_act); float h = g_b.y - g_a.y; ImVec2 c((g_a.x + g_b.x) * .5f, (g_a.y + g_b.y) * .5f); float bat = .5f + .5f * sinf((float)g_t * 3.2f); ok = ok && !g_occupe;
  float g = (a.s * 4 + (ok ? bat * 1.5f : 0) - a.act * 3) * g_e; ImVec2 p(g_a.x - g, g_a.y - g * .7f), q(g_b.x + g, g_b.y + g * .7f);
  p.x += 13 * g_e, q.x -= 13 * g_e, p.y += 7 * g_e, q.y -= 6 * g_e;  // place pour les pointes
  if (ok) { float l = (17 + 3 * bat + 3 * a.s) * g_e, u = (float)g_t * .35f; int n = 22; u = fmodf(u, 2); Couronne(d, {p.x + 3 * g_e, p.y + 3 * g_e}, {q.x + 3 * g_e, q.y + 3 * g_e}, 14 * g_e, n, u, l, C(kNoir, .8f)); Couronne(d, p, q, 14 * g_e, n, u, l, C(g_acc)); Couronne(d, p, q, 14 * g_e, n, u, l * .55f, C(g_chaud)); }
  ImVec4 f = ok ? Mel(kJaune, {1, .93f, .45f, 1}, a.s) : ImVec4(.26f, .23f, .31f, 1); float o = (6 - 5 * a.act) * g_e; float av = (a.act * 4) * g_e;
  Pave(d, {p.x + av, p.y + av}, {q.x + av, q.y + av}, 14 * g_e, f, ok ? kNoir : kIvoire, 3 * g_e, o, 1, ok ? 1 : 0);
  S t = g_occupe ? Tr("PLEASE WAIT...") : Tr("PLAY"); ImFont* fo = g_titre ? g_titre : g_gras; float ta = (g_occupe ? 18 : 30) * g_e; ImVec2 m = Mesure(fo, ta, t); float tri = ta * .42f, l = m.x + (ok ? tri + 12 * g_e : 0), x = c.x - l * .5f + av, y = c.y - m.y * .5f + av;
  ImU32 enc = C(ok ? kNoir : ImVec4(.66f, .62f, .72f, 1)); int v0 = d->VtxBuffer.Size; Ecrit(d, fo, ta, {x, y}, enc, t); if (ok) { float ax = x + m.x + 12 * g_e, ay = c.y + av; oTri(d, {ax, ay - tri * .62f}, {ax + tri, ay}, {ax, ay + tri * .62f}, enc); } Penche(d, v0, c.y, .12f);
}

// Cinq onglets : le lanceur d'origine n'a que trois places. Spider-Man partage la premiere avec MUA 1 (voir spider.inc) ; Ultimate Alliance 3 est une page a nous (voir mua3.inc).
static bool g_quatreClic; static int g_cibleO;  // g_quatre : 0 rien, 1 Spider-Man en plus, 2 Spider-Man a la premiere place ; g_cibleO : onglet voulu a la manette
static int Visuel(int i) { return g_quatre == 2 && !i ? 4 : i; }
namespace spider { static void Changer(); }
static bool Onglet(int place, S id, S t, bool sel) {
  fPlacer({g_oA.x + place * g_oP, g_oA.y}); ImVec2 a, b; bool r = oInvis(id, g_oT, 0) || g_cibleO == place; fMin(&a); fMax(&b); Anim& n = Animer(fId(), fSurvol(0), sel, fActif()); float m = (1 - n.sel) * (3 - n.s * 2) * g_e;
  DL* d = fListe(); Pave(d, {a.x, a.y + m}, {b.x, b.y - (1 - n.sel) * g_e}, 12 * g_e, Mel(Mel(kBouton, kBoutonS, n.s), g_acc, n.sel), Mel({.42f, .38f, .50f, 1}, kIvoire, n.sel > n.s ? n.sel : n.s), (1.5f + 1.2f * n.sel) * g_e, 4 * g_e * n.sel, 1, n.sel);
  float ta = fTaille() * 1.15f, l = b.x - a.x - 34 * g_e; ImVec2 z = Mesure(g_gras, ta, t); if (z.x > l) ta *= l / z.x, z = Mesure(g_gras, ta, t); int v0 = d->VtxBuffer.Size; float cy = (a.y + b.y) * .5f; Ecrit(d, g_gras, ta, {(a.x + b.x - z.x) * .5f, cy - z.y * .5f}, C(Mel(Mel({.80f, .77f, .86f, 1}, kIvoire, n.s), TexteSur(), n.sel)), t); Penche(d, v0, cy, .10f);
  if (r && !g_occupe) { if (!sel) Fx(fxOnglet, Cote()); return true; } return false;
}
static void OngletEnPlus() {
  spider::Changer(); g_cibleO = g_padOnglet && (g_mua3 || g_selOnglet >= 0) ? ((g_mua3 ? 3 : Visuel(g_selOnglet)) + g_padOnglet + 5) % 5 : -1;
  if (Onglet(3, "##ongletmua3", "MARVEL ULTIMATE ALLIANCE 3", g_mua3)) g_mua3 = true;
  if (Onglet(g_quatre == 1 ? 4 : 0, "##ongletplus", g_quatre == 1 ? (g_fr ? "SPIDER-MAN - ALLI\u00c9 OU ENNEMI" : "SPIDER-MAN - FRIEND OR FOE") : "MARVEL ULTIMATE ALLIANCE", false)) g_mua3 = false, g_quatreClic = true;
}
static bool hInvis(S n, V2 t0, int f) {
  ImVec2 t = t0; if (g_quatre && g_dansLanceur && fPlacer && fCurseur && !strcmp(n, "##tab")) { if (!g_nOnglet) { fCurseur(&g_oA); float ec = 8 * g_e; g_oT = {(t.x * 3 + 2 * ec - 4 * ec) / 5, t.y}; g_oP = g_oT.x + ec; g_ctx = AUCUN; OngletEnPlus(); } t = g_oT; fPlacer({g_oA.x + Visuel(g_nOnglet) * g_oP, g_oA.y}); }
  int c = !strcmp(n, "##page") ? PAGE : !strcmp(n, "##tab") ? ONGLET : !strcmp(n, "##play") ? JOUER : AUCUN; ImVec4 nc; if (g_dansLanceur) nc = fStyle().Colors[ImGuiCol_NavCursor], fStyle().Colors[ImGuiCol_NavCursor].w = 0; bool cache = c == JOUER && g_dansLanceur && PageJouer(); if (cache) fPlacer(g_quitter); bool r = oInvis(n, cache ? ImVec2(1, 1) : t, g_dansLanceur && !cache ? f | ImGuiButtonFlags_EnableNav : f); if (cache) r = false; if (g_dansLanceur) fStyle().Colors[ImGuiCol_NavCursor] = nc; g_ctx = g_dansLanceur ? c : AUCUN; if (g_ctx == AUCUN) return r;
  fMin(&g_a); fMax(&g_b); g_surv = fSurvol(0); g_act = fActif(); g_id = fId(); g_pSel = false; if (c == PAGE) Marqueur(fListe()); 
  if (c == PAGE) { int i = g_nPage++; if (i) g_pas = g_a.y - g_pgA.y; g_pgA = g_a; g_pgB = g_b; if (i == g_cible) r = Vise(); }
  if (c == ONGLET) { int i = g_nOnglet++; if (g_padOnglet && g_selOnglet >= 0 && (g_quatre ? Visuel(i) == g_cibleO : i == (g_selOnglet + g_padOnglet + g_nbOnglets) % g_nbOnglets)) r = true; if (r && g_quatre && !g_occupe) g_mua3 = false; } if (g_mua3 && (c == PAGE || c == JOUER)) r = false;
  bool avSpecs = g_specs; if (r && c == PAGE) g_specs = false; if (c == PAGE && !g_specs && g_nPage - 1 == g_selPage) Retenir();
  if (c == JOUER && g_gros) r = true, g_gros = false;
  if (r && c == PAGE && fIO().NavVisible && g_nPage == 1 && g_selPage == 0 && !avSpecs) g_versCorps = true;  // A sur « Jouer » deja ouvert : on va sur le gros bouton
  if (!(c == JOUER && PageJouer())) Noter(); if (r && !g_occupe) { if (c == PAGE) Fx(fxPage, -.4f); else if (c == ONGLET) Fx(fxOnglet, Cote()); }
  if (!cache && FocusNav()) Cadre(fListe(), g_a, g_b, c == PAGE ? 9 * g_e : 13 * g_e);
  if (g_occupe && (c == JOUER || c == ONGLET)) return false;
  if (c == JOUER) { if (g_jouerApres && !g_sauverAvant && g_t - g_tJouer > .25 && PrepVu()) { g_jouerApres = false; return true; } if (r && !g_jouerApres && PrepAvantJouer()) { g_sauverAvant = g_jouerApres = true; g_tJouer = g_t; return false; } if (g_jouerApres) return false; }
  return r;
}
static bool MemeRVB(ImU32 a, V4 b) { ImU32 c = C(b); for (int i = 0; i < 24; i += 8) if (abs((int)(a >> i & 255) - (int)(c >> i & 255)) > 2) return false; return true; }
static void Compteur(DL*, float, float);  static struct { bool f, b; ImVec2 a, z; float r, e; ImU32 c, k; } g_cad;  // cadre du petit compteur d'origine, garde de cote
static void hRectF(DL* d, V2 a, V2 b, ImU32 c, float r, int f) {
  if (g_enJeu && c == IM_COL32(7, 14, 10, 190)) { g_cad.f = true; g_cad.b = false; g_cad.a = a; g_cad.z = b; g_cad.r = r; g_cad.c = c; return; }
  if (!g_dansLanceur) return oRectF(d, a, b, c, r, f);
  if (g_ctx == PAGE) { if (MemeRVB(c, g_acc)) { int i = g_nPage - 1; if (g_specs && g_selVrai >= 0 && i != g_selVrai) g_specs = false; g_selVrai = i; if (!g_specs) g_pSel = true, g_selPage = i; } return; }
  if (g_ctx == ONGLET) {
    bool sel = MemeRVB(c, g_acc); if (sel) g_selOnglet = g_nOnglet - 1; if (g_mua3) sel = false; g_pSel = sel; Anim& n = Animer(g_id, g_surv, sel, g_act); float m = (1 - n.sel) * 3 * g_e - n.s * (1 - n.sel) * 2 * g_e;
    Pave(d, {g_a.x, g_a.y + m}, {g_b.x, g_b.y - (1 - n.sel) * 1 * g_e}, 12 * g_e, Mel(Mel(kBouton, kBoutonS, n.s), g_acc, n.sel), Mel({.42f, .38f, .50f, 1}, kIvoire, n.sel > n.s ? n.sel : n.s), (1.5f + 1.2f * n.sel) * g_e, 4 * g_e * n.sel, 1, n.sel); return;
  }
  if (g_ctx == JOUER) { if (!g_pSel) { g_pSel = true; g_jouerOk = MemeRVB(c, g_acc) || MemeRVB(c, g_chaud); if (!PageJouer()) DessinerJouer(d, g_jouerOk); } return; }
  if (b.y - a.y > 50 * g_e && (MemeRVB(c, kMin[7][1]) || MemeRVB(c, kMin[8][1]))) { Pave(d, {a.x + 2 * g_e, a.y + 2 * g_e}, {b.x - 8 * g_e, b.y - 4 * g_e}, 12 * g_e, MemeRVB(c, kMin[7][1]) ? kMin[7][1] : kMin[8][1], kIvoire, 2.5f * g_e, 5 * g_e, 1, .8f); return; }
  oRectF(d, a, b, c, r > 4 * g_e ? 3 * g_e : r, f);
}
static void hRect(DL* d, V2 a, V2 b, ImU32 c, float r, int f, float e) { if (g_ctx == JOUER) return; if (g_enJeu && g_cad.f && !g_cad.b) { g_cad.b = true; g_cad.k = c; g_cad.e = e; return; } oRect(d, a, b, c, g_dansLanceur ? 0 : r, f, e); }
static void hLigne(DL* d, V2 a, V2 b, ImU32 c, float e) { if (g_dansLanceur && g_pile.empty() && MemeRVB(c, g_acc)) c = C(kIvoire); oLigne(d, a, b, c, e); }
static void hTri(DL* d, V2 a, V2 b, V2 c, ImU32 k) { if (g_ctx == JOUER) { g_ctx = AUCUN; return; } oTri(d, a, b, c, k); }
static void hCercle(DL* d, V2 p, float r, ImU32 c, int n) {
  if (g_ctx == PAGE) { float b = 1 + .12f * sinf((float)g_t * 5); Eclat(d, p, 6.5f * g_e * b, 11 * g_e * b, 9, (float)g_t * .8f, C(kJaune)); ImVec2 m = Mesure(g_gras, 14 * g_e, "!"); Ecrit(d, g_gras, 14 * g_e, {p.x - m.x * .5f, p.y - m.y * .5f}, C(kNoir), "!"); return; }
  oCercle(d, p, r, c, n);
}
static void hDegrade(DL* d, V2 a, V2 b, ImU32 c1, ImU32 c2, ImU32 c3, ImU32 c4) {
  if (g_dansLanceur && c1 == IM_COL32(14, 18, 30, 255)) {  // bandeau du haut
    oDegrade(d, a, b, C(Mel(kNoir, g_acc, .55f)), C(Mel(kNoir, g_acc, .95f)), C(Mel(kNoir, g_acc, .50f)), C(Mel(kNoir, g_acc, .22f)));
    ImVec2 c(a.x + (b.x - a.x) * .28f, b.y + 30 * g_e); float r = (b.x - a.x), rot = (float)fmod(g_t * .05, 6.28318);
    for (int i = 0; i < 26; ++i) { float g = rot + i * 6.28318f / 26; oTri(d, c, {c.x + cosf(g) * r, c.y + sinf(g) * r}, {c.x + cosf(g + .11f) * r, c.y + sinf(g + .11f) * r}, C({1, 1, 1, .055f})); }
    Trame(d, a, b, kNoir, .30f, 12 * g_e, 5 * g_e, false); return;
  }
  oDegrade(d, a, b, c1, c2, c3, c4);
}
static void hAddText(DL* d, V2 p, ImU32 c, S s, S f) {
  S t = Tr(s, f); if (!g_dansLanceur) return oAddText(d, p, c, t, 0);
  if (g_ctx == PAGE) return DessinerPage(d, t);
  if (g_ctx == ONGLET) { Anim& n = g_anim[g_id]; float ta = fTaille() * 1.15f, l = g_b.x - g_a.x - 34 * g_e; ImVec2 m = Mesure(g_gras, ta, t); if (m.x > l) ta *= l / m.x, m = Mesure(g_gras, ta, t); int v0 = d->VtxBuffer.Size; float cy = (g_a.y + g_b.y) * .5f; if (g_quatre) fClip(d, {g_a.x, g_a.y - 4 * g_e}, {g_b.x, g_b.y + 4 * g_e}, false); Ecrit(d, g_gras, ta, {(g_a.x + g_b.x - m.x) * .5f, cy - m.y * .5f}, C(Mel(Mel({.80f, .77f, .86f, 1}, kIvoire, n.s), TexteSur(), n.sel)), t); Penche(d, v0, cy, .10f); if (g_quatre) fDeclip(d); return; }
  oAddText(d, p, c, t, 0);
}
static void hAddTextF(DL* d, ImFont* fo, float ta, V2 p, ImU32 c, S s, S f, float w, const ImVec4* cl) {
  if (g_ctx == JOUER) return;
  if (g_enJeu && g_cad.f) { g_cad.f = false; int l = s ? (int)strlen(s) : 0; if (l > 8 && strstr(s, " FPS  ") && !strcmp(s + l - 3, " ms")) { if (g_dirige) return; ImGuiIO& io = fIO(); return Compteur(d, io.DisplaySize.x, io.DisplaySize.y); }
    oRectF(d, g_cad.a, g_cad.z, g_cad.c, g_cad.r, 0); if (g_cad.b) oRect(d, g_cad.a, g_cad.z, g_cad.k, g_cad.r, 0, g_cad.e); }
  if (g_dansLanceur && g_padActif && s && !strncmp(s, "Enter  Play", 11)) { float x = p.x, y = p.y - 4 * g_e; ImVec4 gr(.80f, .77f, .86f, 1); Bouton(d, x, y, "A", {.45f, .85f, .35f, 1}, "Select"); Bouton(d, x, y, "B", {.95f, .35f, .30f, 1}, "Back"); Bouton(d, x, y, "LB RB", gr, "Pages"); Bouton(d, x, y, "LT RT", gr, "Games"); Bouton(d, x, y, "START", gr, "Play"); if (x > g_basFin) g_basFin = x; return; }
  S t = Tr(s, f);
  if (g_dansLanceur && ta > 28 * g_e && fo == g_gras) {
    if (c != IM_COL32_WHITE) return; ImFont* g = g_titre ? g_titre : fo; float k = Souple((float)g_t / .6f), z = ta * 1.36f; TitreBD(d, g, z, {p.x - (1 - k) * 260 * g_e, p.y - ta * .42f}, s && !strcmp(s, "MARVEL ULTIMATE ALLIANCE") ? kEdition : t, {1, 1, 1, 1}, Mel(g_acc, {1, 1, 1, 1}, .15f), 2.6f * g_e, k); return;
  }
  if (g_dansLanceur && g_pile.empty() && MemeRVB(c, g_acc) && p.y < 100 * g_e) c = C(kIvoire);
  if (g_dansLanceur && g_pile.empty() && s && p.y > g_cB.y) { float x = p.x + Mesure(fo, ta, t).x; if (x > g_basFin) g_basFin = x; }
  if (s && !strncmp(s, "Settings saved. Starting", 24)) {
    SonJeuLance(); { ImVec2 m = Mesure(fo, ta, t); float cx = p.x + m.x * .5f, cy = p.y + m.y * .5f, z = ta * 1.25f; ImVec2 n = Mesure(fo, z, t); float l = n.x * .5f + 40 * g_e, h = n.y * .5f + 18 * g_e; Pave(d, {cx - l, cy - h}, {cx + l, cy + h}, 14 * g_e, kJaune, kNoir, 3.5f * g_e, 8 * g_e, 1, 0); Ecrit(d, fo, z, {cx - n.x * .5f, cy - n.y * .5f + n.y * .05f}, C(kNoir), t); return; }
  }
  oAddTextF(d, fo, ta, p, c, t, 0, w, cl);
}

static bool hButton(S l, V2 t) {
  std::string vis = Visible(l); S tx = Tr(vis.c_str(), 0, true); if (!g_dansLanceur) return oButton(vis == tx ? l : (std::string(tx) + "###" + l).c_str(), t);
  g_ctx = AUCUN; ImGuiStyle& s = fStyle(); ImFont* fo = g_gras ? g_gras : fPolice(); float ta = fTaille() * 1.08f; ImVec2 m = Mesure(fo, ta, tx), z = t; if (z.x == 0) z.x = m.x + s.FramePadding.x * 2 + 12 * g_e;
  if (!strcmp(l, "Quit")) { fCurseur(&g_quitter); if (PageJouer()) g_quitter.x += 222 * g_e, fPlacer(g_quitter); }  // le bouton du coin est masque : les autres prennent sa place
  bool sel = Pareil(s.Colors[ImGuiCol_Button], g_acc); int q[] = {ImGuiCol_Button, ImGuiCol_ButtonHovered, ImGuiCol_ButtonActive, ImGuiCol_Text, ImGuiCol_NavCursor}; ImVec4 v[5]; for (int i = 0; i < 5; ++i) v[i] = s.Colors[q[i]], s.Colors[q[i]] = {0, 0, 0, 0};
  bool r = oButton(l, z); for (int i = 0; i < 5; ++i) s.Colors[q[i]] = v[i];
  ImVec2 a, b; fMin(&a); fMax(&b); bool su = fSurvol(0); Anim& n = Animer(fId(), su, sel, fActif()); DL* d = fListe(); float al = s.Alpha, h = b.y - a.y, k = h * .20f, av = (n.act * 2.5f - n.s * 1.0f * (1 - n.act)) * g_e; bool grand = h > 44 * g_e;
  ClipLarge(d); b.x -= 4 * g_e; ImVec2 A(a.x + av, a.y + av), B(b.x + av, b.y + av); ImVec4 fd = Mel(Mel(kBouton, kBoutonS, n.s), Mel(g_acc, g_chaud, n.s * .6f), n.sel);
  Pave(d, A, B, k, fd, Mel(Mel({.40f, .36f, .48f, 1}, kIvoire, n.s), kIvoire, n.sel), (grand ? 2.5f : 1.4f + n.sel) * g_e, (grand ? 4.5f : 2 + 2 * (n.sel > n.s ? n.sel : n.s)) * g_e * (1 - .8f * n.act), al, n.sel);
  if (n.s > .02f && n.sel < .5f) { fClip(d, {A.x + k, A.y}, {A.x + k + (B.x - A.x - 2 * k) * n.s, B.y}, true); Trame(d, A, B, g_acc, .45f * al * n.s, 8 * g_e, 3 * g_e, true); fDeclip(d); }
  if (grand) ta *= 1.2f, m = Mesure(fo, ta, tx); float pl = B.x - A.x - k * 2 - 6 * g_e; if (m.x > pl) { ta *= pl / m.x; m = Mesure(fo, ta, tx); }
  if (FocusNav()) Cadre(d, A, B, k + 2 * g_e); if (g_padSauver && !strcmp(l, "Save")) r = true; if (g_sauverAvant && !strcmp(l, "Save")) g_sauverAvant = false, r = true, PrepVite(); if (g_partir && !strcmp(l, "Quit")) g_partir = false, r = true; if (g_dansLanceur) { Noter(); if (r) Fx(!strcmp(l, "Save") ? fxSauver : !strcmp(l, "Quit") || !strcmp(l, "Cancel") || !strcmp(l, "Close") ? fxRetour : fxValider, Cote()); }
  Ecrit(d, fo, ta, {(A.x + B.x - m.x) * .5f, (A.y + B.y - m.y) * .5f}, C(Mel(Mel({.88f, .86f, .92f, 1}, {1, 1, 1, 1}, n.s), TexteSur(), n.sel), al), tx); fDeclip(d);
  return r;
}
static bool hSelect(S l, bool sel, int f, V2 t) { std::string v = Visible(l); bool r; if (v.empty()) r = oSelect(l, sel, f, t); else { S x = Tr(v.c_str()); r = oSelect(v == x ? l : (std::string(x) + "###" + l).c_str(), sel, f, t); } if (g_dansLanceur) { Noter(3); if (r) Fx(fxValider, Cote()); } return r; }
static bool hCombo(S l, S ap, int f) {
  if (g_sansTaille && !strcmp(l, "##window_size")) return false;
  if (!g_dansLanceur) return oCombo(l, Tr(ap), f); ImGuiStyle& s = fStyle(); float e = s.FrameBorderSize; ImVec4 a = s.Colors[ImGuiCol_Button], b = s.Colors[ImGuiCol_ButtonHovered], bo = s.Colors[ImGuiCol_Border];
  s.FrameBorderSize = 2 * g_e; s.Colors[ImGuiCol_Button] = g_acc; s.Colors[ImGuiCol_ButtonHovered] = g_chaud; s.Colors[ImGuiCol_Border] = {.60f, .56f, .68f, 1};
  bool r = oCombo(l, Tr(ap), f); s.FrameBorderSize = e; s.Colors[ImGuiCol_Button] = a; s.Colors[ImGuiCol_ButtonHovered] = b; s.Colors[ImGuiCol_Border] = bo;
  if (r) { unsigned id = 0; for (S p = ap; *p; ++p) id = id * 31 + *p; if (g_imgOuv != g_img - 1) g_tOuv = g_t, Fx(fxValider); g_imgOuv = g_img; } else Noter();
  return r;
}
static void hEndCombo() {
  if (g_dansLanceur && g_t - g_tOuv < .22) { DL* d = fListe(); float k = Souple((float)(g_t - g_tOuv) / .20f); ImVec2 p; fFenPos(&p); for (int i = 0; i < d->VtxBuffer.Size; ++i) { ImDrawVert& v = d->VtxBuffer.Data[i]; v.pos.y = p.y + (v.pos.y - p.y) * (.6f + .4f * k); v.col = (v.col & 0xffffff) | (ImU32)((v.col >> 24) * k) << 24; } }
  oEndCombo();
}
static bool hCollapse(S l, int f) { S x = Tr(l); bool r = oCollapse(!strcmp(x, l) ? l : (std::string(x) + "###" + l).c_str(), f); if (g_dansLanceur) { Noter(); static std::unordered_map<unsigned, bool> o; auto q = o.find(fId()); if (q == o.end()) o[fId()] = r; else if (q->second != r) q->second = r, Fx(r ? fxValider : fxRetour); } return r; }
static bool hInput(S l, S h, char* b, size_t n, int f, void* cb, void* u) { return oInput(l, Tr(h), b, n, f, cb, u); }
struct Curs { ImGuiStyle& s; float e; ImVec4 b; Curs() : s(fStyle()), e(s.FrameBorderSize), b(s.Colors[ImGuiCol_Border]) { if (g_dansLanceur) s.FrameBorderSize = 2 * g_e, s.Colors[ImGuiCol_Border] = {.60f, .56f, .68f, 1}; } ~Curs() { s.FrameBorderSize = e; s.Colors[ImGuiCol_Border] = b; } };
static bool hSliderI(S l, int* v, int a, int b, S f, int g) { Curs c; bool r = oSliderI(l, v, a, b, f, g); if (g_dansLanceur) { Noter(); if (r) Fx(fxCurseur, b > a ? ((float)(*v - a) / (b - a) - .5f) : 0); } return r; }
static bool hSliderF(S l, float* v, float a, float b, S f, int g) { Curs c; bool r = oSliderF(l, v, a, b, f, g); if (g_dansLanceur) { Noter(); if (r) Fx(fxCurseur, b > a ? (*v - a) / (b - a) - .5f : 0); } return r; }
static void hProgress(float v, V2 t, S l) { oProgress(v, t, l && *l ? Tr(l) : l); }
static bool hLink(S l) { bool r = oLink(Tr(l)); if (g_dansLanceur) { Noter(); if (r) Fx(fxValider, Cote()); } return r; }
static ImU32 hU32(V4 c) { return oU32(Teinte(c)); }
static void hPushCol(int i, V4 c) { oPushCol(i, Teinte(c)); }
static bool hTouche(ImGuiKey k, bool r) { if (g_choix || (g_mua3 && k != ImGuiKey_F11)) return false; if (g_occupe && (k == ImGuiKey_Enter || k == ImGuiKey_KeypadEnter || k == ImGuiKey_GamepadStart)) return false; static ImGuiKey av; ImGuiKey a = av; av = k; if (!g_enJeu && (k == ImGuiKey_GamepadL1 || k == ImGuiKey_GamepadR1)) { if (oTouche(k, r) && !g_padLa) g_padSuiv = k == ImGuiKey_GamepadL1 ? -1 : 1; return false; }  // LB/RB geres ici ; manettes sans XInput (PlayStation) : a l'image suivante
  bool q = oTouche(k, r); bool jouer = k == ImGuiKey_GamepadStart || (!fIO().NavVisible && ((k == ImGuiKey_Enter && a == ImGuiKey_GamepadR1) || (k == ImGuiKey_KeypadEnter && a == ImGuiKey_Enter)));  // seulement les touches qui lancent le jeu, pas la saisie d'une commande
  if (q && jouer && !g_jouerApres && PrepAvantJouer()) { g_sauverAvant = g_jouerApres = true; g_tJouer = g_t; return false; } return q; }

static const ImWchar kGlyphes[] = {0x20, 0xFF, 0x152, 0x153, 0x178, 0x178, 0x2010, 0x205E, 0}, kGrands[] = {0x20, 0x7E, 0xC0, 0xFF, 0x152, 0x153, 0x2022, 0x2022, 0};
static bool g_avecTitre; static float g_nettete = 1;
static ImFont* hFichier(ImFontAtlas* at, S n, float t, const ImFontConfig* c, const ImWchar* r) {
  std::string m = n ? n : ""; for (auto& x : m) x = (char)tolower(x); auto fin = [&](S q) { size_t l = strlen(q); return m.size() >= l && !m.compare(m.size() - l, l, q); };
  int q = fin("segoeui.ttf") ? 1 : fin("seguisb.ttf") ? 2 : fin("segoeuib.ttf") ? 3 : 0; if (!q) return oFichier(at, n, t, c, r);
  alignas(16) char m1[sizeof(ImFontConfig)]; ImFontConfig* k = (ImFontConfig*)m1; if (c) memcpy(m1, c, sizeof m1); else fCfg(k); k->FontDataOwnedByAtlas = false; if (k->RasterizerDensity < g_nettete) k->RasterizerDensity = g_nettete;
  ImFont* f = q == 1 ? fMemoire(at, (void*)k_comic, sizeof k_comic, t, k, kGlyphes) : fMemoire(at, (void*)k_bangers, sizeof k_bangers, t, k, kGlyphes); if (!f) return oFichier(at, n, t, c, r);
  if (q == 1) g_corps = f; else g_gras = f;
  LogoAjouter(at);
  if (q == 3 && g_avecTitre) { if (c) memcpy(m1, c, sizeof m1); k->FontDataOwnedByAtlas = false; if (k->RasterizerDensity < g_nettete) k->RasterizerDensity = g_nettete; g_titre = fMemoire(at, (void*)k_bangers, sizeof k_bangers, 46, k, kGrands); }
  return f;
}

#define IG(n) "?" n "@ImGui@@"
#define DW(n) "?" n "@ImDrawList@@"
struct Croc { S nom; void* mien; void** orig; bool jeu; };
#define H(n, m, o, j) {n, (void*)&m, (void**)&o, j}
static const Croc kCrocs[] = {
    H(IG("Begin") "YA_NPEBDPEA_NH@Z", hBegin, oBegin, false), H(IG("End") "YAXXZ", hEnd, oEnd, false), H(IG("BeginChild") "YA_NPEBDAEBUImVec2@@HH@Z", hBeginChild, oBeginChild, false), H(IG("EndChild") "YAXXZ", hEndChild, oEndChild, false),
    H(IG("TextUnformatted") "YAXPEBD0@Z", hTextU, oTextU, true), H(IG("Text") "YAXPEBDZZ", hText, oText, true), H(IG("TextColored") "YAXAEBUImVec4@@PEBDZZ", hTextC, oTextC, true), H(IG("TextWrapped") "YAXPEBDZZ", hTextW, oTextW, true),
    H(DW("AddText") "QEAAXAEBUImVec2@@IPEBD1@Z", hAddText, oAddText, true), H(DW("AddText") "QEAAXPEAUImFont@@MAEBUImVec2@@IPEBD2MPEBUImVec4@@@Z", hAddTextF, oAddTextF, true),
    H(IG("CalcTextSize") "YA?AUImVec2@@PEBD0_NM@Z", hCalc, oCalc, true), H("?CalcTextSizeA@ImFont@@QEAA?AUImVec2@@MMMPEBD0PEAPEBD@Z", hCalcF, oCalcF, true),
    H(IG("Button") "YA_NPEBDAEBUImVec2@@@Z", hButton, oButton, true), H(IG("Selectable") "YA_NPEBD_NHAEBUImVec2@@@Z", hSelect, oSelect, true), H(IG("BeginCombo") "YA_NPEBD0H@Z", hCombo, oCombo, false), H(IG("EndCombo") "YAXXZ", hEndCombo, oEndCombo, false),
    H(IG("CollapsingHeader") "YA_NPEBDH@Z", hCollapse, oCollapse, false), H(IG("InputTextWithHint") "YA_NPEBD0PEAD_KHP6AHPEAUImGuiInputTextCallbackData@@@ZPEAX@Z", hInput, oInput, false),
    H(IG("SliderInt") "YA_NPEBDPEAHHH0H@Z", hSliderI, oSliderI, false), H(IG("SliderFloat") "YA_NPEBDPEAMMM0H@Z", hSliderF, oSliderF, false), H(IG("ProgressBar") "YAXMAEBUImVec2@@PEBD@Z", hProgress, oProgress, true), H(IG("TextLink") "YA_NPEBD@Z", hLink, oLink, false),
    H(IG("InvisibleButton") "YA_NPEBDAEBUImVec2@@H@Z", hInvis, oInvis, false), H(DW("AddRectFilled") "QEAAXAEBUImVec2@@0IMH@Z", hRectF, oRectF, true), H(DW("AddRect") "QEAAXAEBUImVec2@@0IMHM@Z", hRect, oRect, true),
    H(DW("AddLine") "QEAAXAEBUImVec2@@0IM@Z", hLigne, oLigne, false), H(DW("AddTriangleFilled") "QEAAXAEBUImVec2@@00I@Z", hTri, oTri, false), H(DW("AddCircleFilled") "QEAAXAEBUImVec2@@MIH@Z", hCercle, oCercle, false), H(DW("AddRectFilledMultiColor") "QEAAXAEBUImVec2@@0IIII@Z", hDegrade, oDegrade, false),
    H(IG("ColorConvertFloat4ToU32") "YAIAEBUImVec4@@@Z", hU32, oU32, false), H(IG("PushStyleColor") "YAXHAEBUImVec4@@@Z", hPushCol, oPushCol, false), H(IG("IsKeyPressed") "YA_NW4ImGuiKey@@_N@Z", hTouche, oTouche, false),
    H("?AddFontFromFileTTF@ImFontAtlas@@QEAAPEAUImFont@@PEBDMPEBUImFontConfig@@PEBG@Z", hFichier, oFichier, true)};

static bool Poser(BYTE*, const BYTE*, size_t);
static int Accrocher(BYTE* base, bool jeu) {
  auto nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew); auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT]; int n = 0;
  for (auto d = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress); d->Name; ++d) {
    if (_stricmp((char*)base + d->Name, "rexruntime.dll")) continue;
    auto a = (ULONGLONG*)(base + d->OriginalFirstThunk); auto t = (ULONGLONG*)(base + d->FirstThunk);
    for (; *a; ++a, ++t) if (!(*a >> 63)) for (auto& c : kCrocs) if ((c.jeu || !jeu) && !strcmp((char*)base + *a + 2, c.nom)) { void* m = c.mien; n += Poser((BYTE*)t, (BYTE*)&m, 8); }
  }
  return n;
}
static bool Style(BYTE* base, bool jeu) {
  g_rt = GetModuleHandleW(L"rexruntime.dll"); if (!g_rt) return false;
  Prendre(fVersion, IG("GetVersion") "YAPEBDXZ"); if (!fVersion || strcmp(fVersion(), "1.92.5")) { Journal("affichage : autre version, rien n'est change"); return false; }
  for (auto& c : kCrocs) if (!(*c.orig = (void*)GetProcAddress(g_rt, c.nom))) { Journal("affichage : %s absent", c.nom); return false; }
  Prendre(fMemoire, "?AddFontFromMemoryTTF@ImFontAtlas@@QEAAPEAUImFont@@PEAXHMPEBUImFontConfig@@PEBG@Z"); Prendre(fCfg, "??0ImFontConfig@@QEAA@XZ");
  Prendre(fRectAjout, "?AddCustomRect@ImFontAtlas@@QEAAHHHPEAUImFontAtlasRect@@@Z"); Prendre(fRectLire, "?GetCustomRect@ImFontAtlas@@QEBA_NHPEAUImFontAtlasRect@@@Z"); Prendre(fImg, DW("AddImage") "QEAAXUImTextureRef@@AEBUImVec2@@111I@Z");
  Prendre(fPopup, IG("IsPopupOpen") "YA_NPEBDH@Z"); Prendre(fNavCurseur, "?SetNavCursorVisible@ImGui@@YAX_N@Z"); Prendre(fNavId, "?SetNavID@ImGui@@YAXIW4ImGuiNavLayer@@IAEBUImRect@@@Z"); Prendre(fFocusIci, IG("SetKeyboardFocusHere") "YAXH@Z");
  Prendre(fMin, IG("GetItemRectMin") "YA?AUImVec2@@XZ"); Prendre(fMax, IG("GetItemRectMax") "YA?AUImVec2@@XZ"); Prendre(fCurseur, IG("GetCursorScreenPos") "YA?AUImVec2@@XZ");
  Prendre(fId, IG("GetItemID") "YAIXZ"); Prendre(fSurvol, IG("IsItemHovered") "YA_NH@Z"); Prendre(fActif, IG("IsItemActive") "YA_NXZ"); Prendre(fStyle, IG("GetStyle") "YAAEAUImGuiStyle@@XZ"); Prendre(fIO, IG("GetIO") "YAAEAUImGuiIO@@XZ");
  Prendre(fTemps, IG("GetTime") "YANXZ"); Prendre(fListe, IG("GetWindowDrawList") "YAPEAUImDrawList@@XZ"); Prendre(fDessus, IG("GetForegroundDrawList") "YAPEAUImDrawList@@XZ"); Prendre(fPolice, IG("GetFont") "YAPEAUImFont@@XZ"); Prendre(fTaille, IG("GetFontSize") "YAMXZ"); Prendre(fDefil, IG("GetScrollY") "YAMXZ");
  Prendre(fConvexe, DW("AddConvexPolyFilled") "QEAAXPEBUImVec2@@HI@Z"); Prendre(fLignes, DW("AddPolyline") "QEAAXPEBUImVec2@@HIHM@Z"); Prendre(fClip, DW("PushClipRect") "QEAAXAEBUImVec2@@0_N@Z"); Prendre(fDeclip, DW("PopClipRect") "QEAAXXZ");
  Prendre(fFenPos, IG("GetWindowPos") "YA?AUImVec2@@XZ"); Prendre(fFenTaille, IG("GetWindowSize") "YA?AUImVec2@@XZ");
  Prendre(fReserve, DW("PrimReserve") "QEAAXHH@Z"); Prendre(fUV, DW("PrimRectUV") "QEAAXAEBUImVec2@@000I@Z");
  Prendre(fFocus, IG("IsItemFocused") "YA_NXZ"); Prendre(fMettreDefil, IG("SetScrollY") "YAXM@Z"); Prendre(fDefilMax, IG("GetScrollMaxY") "YAMXZ");
  void* tous[] = {(void*)fFocus, (void*)fMettreDefil, (void*)fDefilMax, (void*)fReserve, (void*)fUV, (void*)fMemoire, (void*)fCfg, (void*)fMin, (void*)fMax, (void*)fCurseur, (void*)fId, (void*)fSurvol, (void*)fActif, (void*)fStyle, (void*)fIO, (void*)fTemps, (void*)fListe, (void*)fPolice, (void*)fTaille, (void*)fDefil, (void*)fConvexe, (void*)fLignes, (void*)fClip, (void*)fDeclip, (void*)fFenPos, (void*)fFenTaille};
  for (void* p : tous) if (!p) { Journal("affichage : fonction absente"); return false; }
  g_noter = GetEnvironmentVariableA("PATCH_FR_NOTER", 0, 0) > 0; g_avecTitre = true; g_enJeu = jeu; PreparerTrad(); int n = Accrocher(base, jeu); Journal("affichage : %d fonctions remplacees", n); return n > 0;
}
