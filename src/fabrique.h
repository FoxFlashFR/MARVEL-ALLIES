// Reconstruit patch.dat et origine.dat a partir de donnees.mua (seulement des differences) et des fichiers du jeu du joueur. Aucun morceau du jeu n'est donc distribue.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include <algorithm>
#include "miniz.h"
namespace fab {
typedef std::vector<uint8_t> Oct;
struct Sha1 { uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0}; uint8_t b[64]; uint64_t n = 0;
  static uint32_t R(uint32_t x, int k) { return x << k | x >> (32 - k); }
  void bloc(const uint8_t* p) { uint32_t w[80]; for (int i = 0; i < 16; ++i) w[i] = p[4 * i] << 24 | p[4 * i + 1] << 16 | p[4 * i + 2] << 8 | p[4 * i + 3]; for (int i = 16; i < 80; ++i) w[i] = R(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1); uint32_t a = h[0], c = h[1], d = h[2], e = h[3], g = h[4]; for (int i = 0; i < 80; ++i) { uint32_t f, k; if (i < 20) f = (c & d) | (~c & e), k = 0x5A827999; else if (i < 40) f = c ^ d ^ e, k = 0x6ED9EBA1; else if (i < 60) f = (c & d) | (c & e) | (d & e), k = 0x8F1BBCDC; else f = c ^ d ^ e, k = 0xCA62C1D6; uint32_t t = R(a, 5) + f + g + k + w[i]; g = e; e = d; d = R(c, 30); c = a; a = t; } h[0] += a; h[1] += c; h[2] += d; h[3] += e; h[4] += g; }
  void plus(const uint8_t* p, size_t l) { while (l) { size_t k = n % 64, m = std::min(l, 64 - k); memcpy(b + k, p, m); n += m; p += m; l -= m; if (n % 64 == 0) bloc(b); } }
  void fin(uint8_t* o) { uint64_t t = n * 8; uint8_t z = 0x80; plus(&z, 1); z = 0; while (n % 64 != 56) plus(&z, 1); uint8_t q[8]; for (int i = 0; i < 8; ++i) q[i] = (uint8_t)(t >> (56 - 8 * i)); plus(q, 8); for (int i = 0; i < 20; ++i) o[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4))); } };
struct Fich { FILE* f = 0; int64_t taille = 0; ~Fich() { if (f) fclose(f); }
#ifdef _WIN32
  static int va(FILE* f, int64_t p, int w) { return _fseeki64(f, p, w); } static int64_t ou(FILE* f) { return _ftelli64(f); }
#else
  static int va(FILE* f, int64_t p, int w) { return fseeko(f, p, w); } static int64_t ou(FILE* f) { return ftello(f); }
#endif
  bool ouvrir(FILE* x) { f = x; if (!f || va(f, 0, SEEK_END)) return false; taille = ou(f); return taille >= 0; }
  bool lire(int64_t p, size_t n, Oct& o) { o.resize(n); return p >= 0 && p + (int64_t)n <= taille && !va(f, p, SEEK_SET) && fread(o.data(), 1, n, f) == n; } };
static uint32_t G4(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static void P4(Oct& o, uint32_t v) { o.push_back(v >> 24); o.push_back(v >> 16); o.push_back(v >> 8); o.push_back(v); }
template <class T> static T L(const uint8_t*& p) { T v; memcpy(&v, p, sizeof v); p += sizeof v; return v; }
template <class T> static void E(Oct& o, T v) { const uint8_t* p = (const uint8_t*)&v; o.insert(o.end(), p, p + sizeof v); }
const uint32_t SEC = 2048, BLK = 32768;
struct Iga { Fich* f; uint32_t h[12]; Oct toc, S; std::vector<uint32_t> LL, ent; std::vector<uint16_t> M;
  bool ouvrir(Fich* x) { f = x; Oct t; if (!f->lire(0, 48, t)) return false; for (int i = 0; i < 12; ++i) h[i] = G4(&t[4 * i]); if (h[0] != 0x1a414749 || h[1] != 4) return false; uint64_t n = h[3], tot = 48 + 16 * n + 4ull * h[8] + 2ull * h[9] + h[10]; if (tot > 1 << 26 || !f->lire(0, tot, toc)) return false; const uint8_t* p = &toc[48 + 4 * n]; ent.resize(3 * n); for (auto& e : ent) e = G4(p), p += 4; LL.resize(h[8]); for (auto& e : LL) e = G4(p), p += 4; M.resize(h[9]); for (auto& e : M) e = p[0] << 8 | p[1], p += 2; S.assign(p, p + h[10]); return true; }
  static int kl(uint32_t s) { uint32_t k = (s + SEC - 1) / SEC; return k <= 0x7f ? 0 : k <= 0x7fff ? 1 : 2; }
  uint32_t T(int k, size_t i) const { return k == 0 ? S.at(i) : k == 1 ? M.at(i) : LL.at(i); }
  bool lire(uint32_t i, Oct& o) { uint32_t off = ent[3 * i], sz = ent[3 * i + 1], c = ent[3 * i + 2]; if (c >> 28) return f->lire(off, sz, o); int k = kl(sz), sh = k == 0 ? 7 : k == 1 ? 15 : 31; uint32_t m = (1u << sh) - 1; o.resize(sz); Oct z; for (uint32_t q = 0; q < sz; q += BLK, ++c) { uint32_t v = T(k, c), want = std::min(BLK, sz - q); int64_t p = off + (int64_t)(v & m) * SEC; if (v >> sh) { if (!f->lire(p, 2, z)) return false; uint32_t l = z[0] << 8 | z[1]; if (!f->lire(p + 2, l, z)) return false; if (tinfl_decompress_mem_to_mem(&o[q], want, z.data(), l, TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF) != want) return false; } else { if (!f->lire(p, want, z)) return false; memcpy(&o[q], z.data(), want); } } return true; } };
typedef std::vector<std::pair<int, Oct>> Blocs;
static void Rond(Oct& o) { o.resize((o.size() + SEC - 1) / SEC * SEC); }
static Blocs Coder(const Oct& d) { Blocs r; static const mz_uint fl = tdefl_create_comp_flags_from_zip_params(9, -15, 0); for (size_t i = 0; i < d.size(); i += BLK) { size_t n = std::min<size_t>(BLK, d.size() - i); Oct z(n + 1024), b(d.begin() + i, d.begin() + i + n); size_t k = tdefl_compress_mem_to_mem(&z[2], z.size() - 2, &d[i], n, fl); z.resize(k ? k + 2 : 0); if (k && k < 65536) { z[0] = k >> 8; z[1] = (uint8_t)k; } Rond(b); Oct zz = z; Rond(zz); if (k && k < 65536 && zz.size() < b.size()) r.push_back({1, zz}); else r.push_back({0, b}); } return r; }
static bool Defaire(const uint8_t* s, size_t ls, const Oct& o, uint32_t taille, Oct& r) { const uint8_t *p = s, *fin = s + ls; if (ls < 4) return false; uint32_t n = L<uint32_t>(p); if ((uint64_t)n * 8 + 4 > ls) return false; const uint8_t* lit = p + 8 * (size_t)n; r.clear(); r.reserve(taille); while (n--) { uint32_t a = L<uint32_t>(p), k = L<uint32_t>(p); if (a == 0xffffffff) { if (k > (size_t)(fin - lit)) return false; r.insert(r.end(), lit, lit + k); lit += k; } else { if ((uint64_t)a + k > o.size()) return false; r.insert(r.end(), o.begin() + a, o.begin() + a + k); } if (r.size() > taille) return false; } return r.size() == taille; }
struct Chg { uint32_t i; Oct d; };
// Meme construction que l'outil d'origine : nouvelle table + fichiers changes a la fin de l'archive.
static bool Assembler(Iga& a, std::vector<Chg>& ch, Oct& tete, Oct& ajout) {
  uint32_t n = a.h[3], no = a.h[6]; if (no % SEC) return false; std::vector<int> neuf(n, -1); for (size_t k = 0; k < ch.size(); ++k) { if (ch[k].i >= n) return false; neuf[ch[k].i] = (int)k; }
  auto taille = [&](uint32_t i) { return neuf[i] >= 0 ? (uint32_t)ch[neuf[i]].d.size() : a.ent[3 * i + 1]; }; uint64_t cnt[3] = {}; for (uint32_t i = 0; i < n; ++i) if (neuf[i] >= 0 || !(a.ent[3 * i + 2] >> 28)) cnt[Iga::kl(taille(i))] += (taille(i) + BLK - 1) / BLK + 1;
  uint64_t tl = 48 + 16ull * n + cnt[2] * 4 + cnt[1] * 2 + cnt[0], hl = (tl + SEC - 1) / SEC * SEC, pos = no; std::vector<uint32_t> T[3], en(3 * n), ord(n); for (uint32_t i = 0; i < n; ++i) ord[i] = i;
  std::stable_sort(ord.begin(), ord.end(), [&](uint32_t x, uint32_t y) { int p = Iga::kl(a.ent[3 * x + 1]), q = Iga::kl(a.ent[3 * y + 1]); return p != q ? p < q : a.ent[3 * x + 2] < a.ent[3 * y + 2]; }); ajout.clear();
  for (uint32_t i : ord) { uint32_t off = a.ent[3 * i], sz = a.ent[3 * i + 1], c = a.ent[3 * i + 2]; if (c >> 28 && neuf[i] < 0) { uint32_t o = off; if (sz && off < hl) { Oct z; if (!a.f->lire(off, sz, z)) return false; Rond(z); o = (uint32_t)pos; ajout.insert(ajout.end(), z.begin(), z.end()); pos += z.size(); } en[3 * i] = o; en[3 * i + 1] = sz; en[3 * i + 2] = c; continue; } Blocs bl; bool dep = false; int k0 = Iga::kl(sz), s0 = k0 == 0 ? 7 : k0 == 1 ? 15 : 31; uint32_t m0 = (1u << s0) - 1, nb = (sz + BLK - 1) / BLK;
    if (neuf[i] >= 0) bl = Coder(ch[neuf[i]].d), dep = true; else if (sz && off < hl) { for (uint32_t k = 0; k < nb; ++k) { uint32_t u = a.T(k0, c + k), v = a.T(k0, c + k + 1); Oct z; if (!a.f->lire(off + (int64_t)(u & m0) * SEC, (size_t)((v & m0) - (u & m0)) * SEC, z)) return false; bl.push_back({(int)(u >> s0), z}); } dep = true; }
    int k = Iga::kl(taille(i)); uint32_t ix = (uint32_t)T[k].size(), o = off; if (!dep) { for (uint32_t q = 0; q <= nb; ++q) T[k].push_back(a.T(k0, c + q)); } else { int sh = k == 0 ? 7 : k == 1 ? 15 : 31; uint32_t s = 0; o = (uint32_t)pos; for (auto& b : bl) { T[k].push_back((uint32_t)b.first << sh | s); s += (uint32_t)(b.second.size() / SEC); ajout.insert(ajout.end(), b.second.begin(), b.second.end()); } T[k].push_back(s); pos += (uint64_t)s * SEC; }
    en[3 * i] = o; en[3 * i + 1] = taille(i); en[3 * i + 2] = ix; }
  if (pos >> 32) return false; uint32_t h[12]; memcpy(h, a.h, sizeof h); h[2] = (uint32_t)tl - 48; h[6] = (uint32_t)pos; h[8] = (uint32_t)T[2].size(); h[9] = (uint32_t)T[1].size(); h[10] = (uint32_t)T[0].size(); tete.clear(); for (uint32_t v : h) P4(tete, v); tete.insert(tete.end(), a.toc.begin() + 48, a.toc.begin() + 48 + 4 * n); for (uint32_t v : en) P4(tete, v); for (uint32_t v : T[2]) P4(tete, v); for (uint32_t v : T[1]) tete.push_back(v >> 8), tete.push_back((uint8_t)v); for (uint32_t v : T[0]) tete.push_back((uint8_t)v); if (tete.size() != tl) return false; Rond(tete); return true;
}
// ouvre(rel) : fichier du jeu ; rend le nombre de fichiers prets, -1 si donnees.mua est abime, et compte les fichiers differents.
template <class O, class A> static int Fabriquer(const Oct& don, O ouvre, A avance, Oct& patch, Oct& orig, int& autres) {
  autres = 0; if (don.size() < 20 || memcmp(don.data(), "MUADELT1", 8)) return -1; const uint8_t* p = &don[8]; uint32_t nb = L<uint32_t>(p), lb = L<uint32_t>(p), crc = L<uint32_t>(p); if (lb > 1u << 28) return -1; Oct br(lb); if (tinfl_decompress_mem_to_mem(br.data(), lb, p, don.size() - 20, TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF) != lb || mz_crc32(mz_crc32(0, 0, 0), br.data(), lb) != crc) return -1;
  p = br.data(); int bons = 0, bo = 0; patch.assign({'M', 'U', 'A', '2', 'F', 'R', '0', '2', 0, 0, 0, 0}); orig.assign({'M', 'U', 'A', '2', 'O', 'R', '0', '1', 0, 0, 0, 0});
  for (uint32_t r = 0; r < nb; ++r) { avance((int)r, (int)nb); char t = (char)*p++; uint16_t l = L<uint16_t>(p); std::string nom((const char*)p, l); p += l; int64_t sz = L<int64_t>(p), no = L<int64_t>(p); const uint8_t* sha = p; p += 20; int32_t nc = L<int32_t>(p); struct D { int32_t i; uint32_t ln; const uint8_t* s; uint32_t ls; }; std::vector<D> ds; for (int k = 0; k < nc; ++k) { D d; d.i = L<int32_t>(p); d.ln = L<uint32_t>(p); d.ls = L<uint32_t>(p); d.s = p; p += d.ls; ds.push_back(d); }
    Fich f; bool ok = f.ouvrir(ouvre(nom)) && f.taille == sz; Oct H, A_, q, tt; Iga a;
    if (ok && t == 'F') { ok = f.lire(0, (size_t)sz, tt) && ds.size() == 1 && Defaire(ds[0].s, ds[0].ls, tt, ds[0].ln, H); }
    else if (ok) { ok = a.ouvrir(&f) && a.h[6] == (uint64_t)no && f.lire(no, (size_t)(sz - no), q); std::vector<Chg> ch; for (auto& d : ds) { if (!ok) break; Oct o; Chg c; c.i = d.i; ok = (uint32_t)d.i < a.h[3] && a.lire(d.i, o) && Defaire(d.s, d.ls, o, d.ln, c.d); ch.push_back(std::move(c)); } ok = ok && Assembler(a, ch, H, A_) && f.lire(0, H.size(), tt); }
    if (ok) { Sha1 s; s.plus(tt.data(), tt.size()); s.plus(q.data(), q.size()); uint8_t e[20]; s.fin(e); ok = !memcmp(e, sha, 20); } if (!ok) { ++autres; continue; }
    patch.push_back(t); E<uint16_t>(patch, l); patch.insert(patch.end(), nom.begin(), nom.end()); E<int64_t>(patch, sz); E<int64_t>(patch, t == 'F' ? 0 : (int64_t)H.size()); E<int64_t>(patch, no); patch.insert(patch.end(), sha, sha + 20); E<int32_t>(patch, (int32_t)H.size()); E<int32_t>(patch, (int32_t)A_.size()); patch.insert(patch.end(), H.begin(), H.end()); patch.insert(patch.end(), A_.begin(), A_.end()); ++bons;
    if (t == 'P' || t == 'F') { int64_t pos = no; Oct h0; if (t == 'P') { uint32_t k = 0xffffffff; for (size_t i = 0; i < a.ent.size(); i += 3) if (a.ent[i + 1]) k = std::min(k, a.ent[i]); if (!f.lire(0, k, h0)) return -1; } else h0 = tt, pos = 0; orig.push_back(t); E<uint16_t>(orig, l); orig.insert(orig.end(), nom.begin(), nom.end()); E<int64_t>(orig, sz); E<int64_t>(orig, pos); E<int32_t>(orig, (int32_t)h0.size()); E<int32_t>(orig, (int32_t)q.size()); orig.insert(orig.end(), h0.begin(), h0.end()); orig.insert(orig.end(), q.begin(), q.end()); ++bo; }
  }
  memcpy(&patch[8], &bons, 4); memcpy(&orig[8], &bo, 4); return bons;
}
}  // namespace fab
