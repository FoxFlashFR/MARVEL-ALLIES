// Les polices de l'edition Gold n'ont que les lettres anglaises et italiennes. On y ajoute les lettres francaises, dessinees a partir de ses propres lettres, dans la partie vide de l'image. Rien n'est ecrit sur le disque.
namespace lettres {
typedef std::string Oct; typedef uint32_t u32;
static u32 l32(const Oct& b, size_t p) { u32 v = 0; if (p + 4 <= b.size()) memcpy(&v, &b[p], 4); return v; } static void p32(Oct& b, size_t p, u32 v) { memcpy(&b[p], &v, 4); }
struct Glyphe { float base = 0, haut = 0, av = 0, dx = 0, s = 0, s2 = 0, t = 0, t2 = 0, larg = 0; size_t noeud = 0; };
static const char* const kChamps[] = {"baseline", "height", "horizadvance", "horizoffset", "s", "s2", "t", "t2", "width"};
static float& Champ(Glyphe& g, int i) { float* f[] = {&g.base, &g.haut, &g.av, &g.dx, &g.s, &g.s2, &g.t, &g.t2, &g.larg}; return *f[i]; }
static bool Table(const Oct& b, Glyphe* g) {  // noeuds : nom, suivant, enfant, nombre, puis (nom, valeur) ; des positions dans le fichier
  size_t p = 8, fin = l32(b, 8); int n = 0; if (l32(b, 0) != 0x11b1 || fin > b.size()) return false; Oct z = b; z += '\0';
  while (p + 16 <= fin) { u32 k = l32(b, p + 12), nom = l32(b, p); if (k > 64 || nom >= b.size() || p + 16 + 8 * k > fin) return false;
    if (!strcmp(&z[nom], "glyph")) { Glyphe x; x.noeud = p; int num = -1; for (u32 i = 0; i < k; ++i) { u32 a = l32(b, p + 16 + 8 * i), v = l32(b, p + 20 + 8 * i); if (a >= b.size() || v >= b.size()) return false; if (!strcmp(&z[a], "num")) num = atoi(&z[v]); for (int c = 0; c < 9; ++c) if (!strcmp(&z[a], kChamps[c])) Champ(x, c) = (float)atof(&z[v]); } if (num >= 0 && num < 256) g[num] = x, ++n; }
    p += 16 + 8 * k; }
  return n == 256;
}
static void Ranger(Oct& b, const Glyphe& g0) { Glyphe g = g0; u32 k = l32(b, g.noeud + 12); for (u32 i = 0; i < k; ++i) for (int c = 0; c < 9; ++c) if (!strcmp(&b[l32(b, g.noeud + 16 + 8 * i)], kChamps[c])) { char v[24]; snprintf(v, 24, "%.9g", Champ(g, c)); u32 o = (u32)b.size(); b.append(v, strlen(v) + 1); p32(b, g.noeud + 20 + 8 * i, o); } }
struct Pix { float a, f; };  // opacite, et part de blanc entre le contour et l'interieur
struct Case { int w, h; std::vector<Pix> p; Case(int w, int h) : w(w), h(h), p(w * h, Pix{0, 0}) {} void Poser(int x, int y, Pix q) { if (x < 0 || y < 0 || x >= w || y >= h || q.a <= 0) return; Pix& d = p[y * w + x]; float a = d.a > q.a ? d.a : q.a, f = d.a * d.f > q.a * q.f ? d.a * d.f : q.a * q.f; d.a = a; d.f = a > 0 ? f / a : 0; } };
struct Police { Oct& img; size_t o; int W, H; float r, v, b; uint8_t* At(int x, int y) { return (uint8_t*)&img[o + ((size_t)(H - 1 - y) * W + x) * 4]; } };
static void Copier(Police& P, const Glyphe& g, Case& c, int dx, int dy, int saute = 0) {  // « saute » : lignes du haut laissees de cote
  int x0 = (int)(g.s * P.W + .5f), y0 = (int)(g.t * P.H + .5f), w = (int)(g.larg + .5f), h = (int)(g.haut + .5f); for (int y = saute; y < h; ++y) for (int x = 0; x < w; ++x) { uint8_t* q = P.At(x0 + x, y0 + y); float d = (255 - P.r) * (255 - P.r) + (255 - P.v) * (255 - P.v) + (255 - P.b) * (255 - P.b), f = ((q[0] - P.r) * (255 - P.r) + (q[1] - P.v) * (255 - P.v) + (q[2] - P.b) * (255 - P.b)) / d; c.Poser(dx + x, dy + y, {q[3] / 255.f, f < 0 ? 0 : f > 1 ? 1 : f}); }
}
static void Trait(Case& c, float ax, float ay, float bx, float by, float ep) {  // trait plein, avec le contour d'un point des autres lettres
  for (int y = 0; y < c.h; ++y) for (int x = 0; x < c.w; ++x) { float px = x + .5f - ax, py = y + .5f - ay, vx = bx - ax, vy = by - ay, l = vx * vx + vy * vy, t = l > 0 ? (px * vx + py * vy) / l : 0; t = t < 0 ? 0 : t > 1 ? 1 : t; float d = sqrtf((px - t * vx) * (px - t * vx) + (py - t * vy) * (py - t * vy)), f = ep - d + .5f, a = ep + 1.1f - d + .5f; f = f < 0 ? 0 : f > 1 ? 1 : f; a = a < 0 ? 0 : a > 1 ? 1 : a; c.Poser(x, y, {a, f}); }
}
struct Lettre { uint8_t code, bas, acc; };  // acc : ^ : , ' et e pour « oe »
static const Lettre kGrande[] = {{0xc9, 'E', '\''}, {0xca, 'E', '^'}, {0xcb, 'E', ':'}, {0xc5, 'A', '^'}, {0xce, 'I', '^'}, {0xcf, 'I', ':'}, {0xd4, 'O', '^'}, {0xd6, 'O', ':'}, {0xdb, 'U', '^'}, {0xdc, 'U', ':'}, {0xc7, 'C', ','}, {0xd8, 'O', 'E'}};
static const Lettre kPetite[] = {{0xea, 'e', '^'}, {0xeb, 'e', ':'}, {0xe2, 'a', '^'}, {0xee, 0xec, '^'}, {0xef, 0xec, ':'}, {0xf4, 'o', '^'}, {0xf6, 'o', ':'}, {0xfb, 'u', '^'}, {0xfc, 'u', ':'}, {0xe7, 'c', ','}, {0xf8, 'o', 'e'}};
static bool Ajouter(Oct& table, Oct& igb, int W, int H, bool grande) {
  static Glyphe g[256]; for (auto& x : g) x = Glyphe(); if (!Table(table, g) || igb.size() < (size_t)W * H * 4 + 48) return false; Police P = {igb, igb.size() - (size_t)W * H * 4, W, H, grande ? 98.f : 0.f, grande ? 172.f : 0.f, grande ? 255.f : 0.f};
  float e = g['E'].haut / 36; std::vector<char> pris(W * H); auto Prendre = [&](int x0, int y0, int x1, int y1) { for (int y = y0 < 0 ? 0 : y0; y < y1 && y < H; ++y) for (int x = x0 < 0 ? 0 : x0; x < x1 && x < W; ++x) pris[y * W + x] = 1; };
  for (int c = 0; c < 256; ++c) if (g[c].larg > 0) Prendre((int)(g[c].s * W + .5f) - 1, (int)(g[c].t * H + .5f) - 1, (int)(g[c].s2 * W + .5f) + 1, (int)(g[c].t2 * H + .5f) + 1); for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) if (P.At(x, y)[3]) pris[y * W + x] = 1;
  auto Un = [&](const Lettre& l) {
    const Glyphe& b = g[l.bas]; int w = (int)(b.larg + .5f), h = (int)(b.haut + .5f), saute = 0; if (w < 2 || h < 2) return false; if (l.bas == 0xec) saute = h - (int)(g['e'].haut + .5f);  // « i » sans son point : le bas de « i accent grave »
    int nu = h - saute, sup = l.acc == ',' || l.acc == 'E' || l.acc == 'e' ? 0 : (int)((grande ? 11 : 12) * (grande ? e : 14 / 36.f * g['e'].haut / 14) + 1.5f), sous = l.acc == ',' ? (int)(grande ? 9 * e + .5f : 5) : 0, marge = l.bas == 0xec || l.bas == 'I' ? (int)(grande ? 5 * e : 3) : 0, plus = 0; Glyphe n = b;
    if (l.acc == 'E' || l.acc == 'e') { int r = (int)(b.larg * (grande ? .30f : .30f) + .5f); plus = (int)(g[l.acc].larg + .5f) - r; n.av = b.av + g[l.acc].av - (r - (b.larg - b.av) * .5f - (g[l.acc].larg - g[l.acc].av) * .5f); }
    Case c(w + 2 * marge + plus, nu + sup + sous); Copier(P, b, c, marge, sup - saute, saute); if (plus) Copier(P, g[l.acc], c, w + plus - (int)(g[l.acc].larg + .5f), sup + nu - (int)(g[l.acc].haut + .5f));
    float pen = grande ? .20f : .16f, m = marge + b.dx * 0 + w * .5f + (grande ? 5.5f * e : 2.3f), k = grande ? e : 1;  // milieu de l'accent, decale comme les lettres penchees
    if (l.acc == '^') { float L = grande ? 7.6f * k : 3.6f, y0 = grande ? 3.4f * k : 1.9f, y1 = grande ? 8.6f * k : 4.4f, ep = grande ? 1.75f * k : .75f, i = (y1 - y0) * pen; Trait(c, m - L - i, y1, m, y0, ep); Trait(c, m, y0, m + L - i, y1, ep); }
    if (l.acc == ':') { float L = grande ? 5.6f * k : 2.6f, y = grande ? 5.6f * k : 3.2f, ep = grande ? 2.3f * k : 1.05f; Trait(c, m - L, y, m - L, y, ep); Trait(c, m + L, y, m + L, y, ep); }
    if (l.acc == '\'') { float y0 = 3.2f * k, y1 = 8.4f * k; Trait(c, m + 4.2f * k, y0, m - 1.6f * k, y1, 1.8f * k); }
    if (l.acc == ',') { float y = (float)(nu + sup) - (grande ? 2.2f * k : 1.8f), x = marge + w * .5f - (grande ? 2.5f * k : 1), u = grande ? k : .52f, ep = grande ? 1.35f * k : .62f; Trait(c, x + 1 * u, y, x, y + 3.2f * u, ep); Trait(c, x, y + 3.2f * u, x + 2.6f * u, y + 4.6f * u, ep); Trait(c, x + 2.6f * u, y + 4.6f * u, x + 1.2f * u, y + 7.4f * u, ep); Trait(c, x + 1.2f * u, y + 7.4f * u, x - 3.2f * u, y + 7.2f * u, ep); }
    int cx = -1, cy = 0; for (int y = 1; cx < 0 && y + c.h < H; ++y) for (int x = 1; x + c.w < W; ++x) { int bute = -1; for (int j = 0; bute < 0 && j < c.h; ++j) for (int i = c.w - 1; i >= 0; --i) if (pris[(y + j) * W + x + i]) { bute = x + i; break; } if (bute < 0) { cx = x; cy = y; break; } x = bute; } if (cx < 0) return false; Prendre(cx - 1, cy - 1, cx + c.w + 1, cy + c.h + 1);
    for (int y = 0; y < c.h; ++y) for (int x = 0; x < c.w; ++x) { Pix q = c.p[y * c.w + x]; uint8_t* d = P.At(cx + x, cy + y); d[0] = (uint8_t)(P.r + (255 - P.r) * q.f + .5f); d[1] = (uint8_t)(P.v + (255 - P.v) * q.f + .5f); d[2] = (uint8_t)(P.b + (255 - P.b) * q.f + .5f); d[3] = (uint8_t)(q.a * 255 + .5f); }
    n.larg = (float)c.w; n.haut = (float)c.h; n.base = b.base - saute + sup; n.dx = b.dx - marge; n.s = (float)cx / W; n.s2 = (float)(cx + c.w) / W; n.t = (float)cy / H; n.t2 = (float)(cy + c.h) / H; n.noeud = g[l.code].noeud; Ranger(table, n); if (grande) { n.noeud = g[l.code + 32].noeud; Ranger(table, n); if (l.code == 0xc5) n.noeud = g[0xe2].noeud, Ranger(table, n); } return true; };
  for (auto& l : kGrande) if (!(l.acc == '\'' && !grande) && !Un(l)) return false; if (!grande) for (auto& l : kPetite) if (!Un(l)) return false; return true;
}
}
