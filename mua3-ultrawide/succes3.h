// Succes de Marvel Ultimate Alliance 3, faits pour MARVEL ALLIES : la version Switch n'en a aucun. Tout vient de la sauvegarde du jeu, seulement lue (disposition decrite par le portage MUA3 Native).
// Partage entre le lanceur (page SUCCES) et le module en jeu (bandeau). Les succes gagnes sont notes, avec leur date, dans marvel-allies-succes.txt a cote du jeu : une nouvelle partie ne les enleve pas.
#pragma once
#include <windows.h>
#include <stdio.h>
#include <string>
#include <vector>
namespace s3 {
struct Succes { std::string id, nom[2], texte[2]; int points, genre, valeur; bool gagne; std::string date; };  // genre : 0 chapitre, 1 heros, 2 taille d'equipe, 3 niveau ; [0] francais, [1] anglais
struct Etat { bool ok = false; int chapitre = 0, equipe = 0, niveau = 0; bool heros[40] = {}; };
static const struct { const char *fr, *en; } kHeros[40] = {{"Captain America", 0}, {"Iron Man", 0}, {"Hawkeye", 0}, {"Wasp", 0}, {"Vision", 0}, {"La Veuve Noire", "Black Widow"}, {"Falcon", 0}, {"Black Panther", 0}, {"Tornade", "Storm"}, {"Deadpool", 0}, {"Hulk", 0}, {"Thor", 0}, {"Loki", 0}, {"Valkyrie", 0}, {"Captain Marvel", 0}, {"Star-Lord", 0}, {"Gamora", 0}, {"Drax", 0}, {"Rocket et Groot", "Rocket and Groot"}, {"Spider-Man", 0}, {"Spider-Gwen", 0}, {"Miles Morales", 0}, {"Venom", 0}, {"Daredevil", 0}, {"Luke Cage", 0}, {"Iron Fist", 0}, {"Elektra", 0}, {"Wolverine", 0}, {"Psylocke", 0}, {"Nightcrawler", 0}, {"Magneto", 0}, {"Black Bolt", 0}, {"Medusa", 0}, {"Crystal", 0}, {"Ms. Marvel", 0}, {"Doctor Strange", 0}, {"Scarlet Witch", 0}, {"Elsa Bloodstone", 0}, {"Ghost Rider", 0}, {"Thanos", 0}};
static std::vector<Succes> Liste() {
  std::vector<Succes> v; char id[32], a[120], b[120]; static const char* const c[10][2] = {{"\u00c0 l'assaut !", "Onward!"}, {"Toujours plus loin", "Further and further"}, {"Sur les toits", "On the rooftops"}, {"Rien ne nous arr\u00eate", "Nothing stops us"}, {"Mi-parcours", "Halfway there"}, {"L'union fait la force", "Strength in numbers"}, {"Sans rel\u00e2che", "Relentless"}, {"Au bord du gouffre", "On the brink"}, {"L'heure approche", "The hour is near"}, {"La derni\u00e8re ligne droite", "The final stretch"}};
  for (int i = 2; i <= 11; ++i) { sprintf(id, "chapitre_%d", i); sprintf(a, "Atteins le chapitre %d de l'histoire.", i); sprintf(b, "Reach chapter %d of the story.", i); v.push_back({id, {c[i - 2][0], c[i - 2][1]}, {a, b}, i < 11 ? 25 : 50, 0, i, false, ""}); }
  static const struct { int n, p; const char *f, *e; } eq[] = {{5, 10, "Petite bande", "Small crew"}, {10, 20, "Belle \u00e9quipe", "Quite a team"}, {20, 30, "L'alliance grandit", "The alliance grows"}, {30, 40, "Arm\u00e9e de h\u00e9ros", "Army of heroes"}, {40, 100, "Ultime alliance", "Ultimate alliance"}}; for (auto& q : eq) { sprintf(id, "equipe_%d", q.n); sprintf(a, "Aie %d h\u00e9ros dans ton \u00e9quipe.", q.n); sprintf(b, "Have %d heroes on your team.", q.n); v.push_back({id, {q.f, q.e}, {a, b}, q.p, 2, q.n, false, ""}); }
  static const struct { int n, p; const char *f, *e; } nv[] = {{10, 10, "Bien parti", "Off to a good start"}, {25, 20, "\u00c7a commence \u00e0 peser", "Getting serious"}, {50, 40, "V\u00e9t\u00e9ran", "Veteran"}, {100, 100, "L\u00e9gende vivante", "Living legend"}}; for (auto& q : nv) { sprintf(id, "niveau_%d", q.n); sprintf(a, "Am\u00e8ne un h\u00e9ros au niveau %d.", q.n); sprintf(b, "Bring a hero to level %d.", q.n); v.push_back({id, {q.f, q.e}, {a, b}, q.p, 3, q.n, false, ""}); }
  for (int i = 0; i < 40; ++i) { sprintf(id, "heros_%02d", i); const char* e = kHeros[i].en ? kHeros[i].en : kHeros[i].fr; v.push_back({id, {kHeros[i].fr, e}, {i == 18 ? "Rocket et Groot rejoignent ton \u00e9quipe." : std::string(kHeros[i].fr) + " rejoint ton \u00e9quipe.", i == 18 ? "Rocket and Groot join your team." : std::string(e) + " joins your team."}, i == 39 ? 50 : 10, 1, i, false, ""}); }
  return v;
}
static bool Octets(const std::wstring& f, std::string& s) { HANDLE h = CreateFileW(f.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return false; DWORD n = GetFileSize(h, 0), l = 0; bool ok = n < 4u << 20; if (ok) { s.assign(n, 0); ok = !n || (ReadFile(h, &s[0], n, &l, 0) && l == n); } CloseHandle(h); return ok; }
// Ce qui vient de se passer dans la partie, avant toute sauvegarde : a la seconde ou un heros rejoint l'equipe, le jeu ouvre son affiche (Important_0022_VENOM), et le fichier CHAPTER_002 quand un chapitre commence. Le portage note chaque fichier ouvert dans mua3.log.
static Etat g_direct;
static bool Suivre(const std::wstring& dos) {  // lit ce que le journal a de nouveau ; vrai s'il y a un heros ou un chapitre de plus
  static LONGLONG pos; static DWORD qui[3]; static std::string reste; bool neuf = false; HANDLE h = CreateFileW((dos + L"\\mua3.log").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return false;
  BY_HANDLE_FILE_INFORMATION q; LARGE_INTEGER n, p; if (GetFileInformationByHandle(h, &q) && GetFileSizeEx(h, &n)) { DWORD x[3] = {q.dwVolumeSerialNumber, q.nFileIndexHigh, q.nFileIndexLow}; if (memcmp(x, qui, sizeof x) || n.QuadPart < pos) { memcpy(qui, x, sizeof x); pos = 0; reste.clear(); }
    p.QuadPart = pos; static char t[1 << 16]; DWORD l; if (n.QuadPart > pos && SetFilePointerEx(h, p, 0, FILE_BEGIN)) for (int k = 0; k < 256 && ReadFile(h, t, sizeof t, &l, 0) && l; ++k) { pos += l; reste.append(t, l); size_t a = 0, z; while ((z = reste.find('\n', a)) != reste.npos) { size_t i; if (reste.compare(a, 1, "[") == 0) { std::string s = reste.substr(a, z - a); if ((i = s.find("81_Important_msg_still/Important_")) != s.npos) { const char* c = s.c_str() + i + 33; int v = atoi(c); if (c[0] == '0' && c[4] == '_' && v >= 0 && v < 40 && !g_direct.heros[v]) g_direct.heros[v] = neuf = true; } else if ((i = s.find("ChapterSCDATA/CHAPTER_")) != s.npos) { int v = atoi(s.c_str() + i + 22); if (v >= 1 && v <= 11 && v > g_direct.chapitre) g_direct.chapitre = v, neuf = true; } } a = z + 1; } reste.erase(0, a); if (reste.size() > 8192) reste.clear(); } }
  CloseHandle(h); if (neuf) g_direct.ok = true; return neuf;
}
static void Meler(Etat& e) {  // la sauvegarde + ce qui vient de se passer
  const Etat& d = g_direct; if (!d.ok) return; e.ok = true; if (d.chapitre > e.chapitre) e.chapitre = d.chapitre; int n = 0; for (int i = 0; i < 40; ++i) { e.heros[i] = e.heros[i] || d.heros[i]; n += e.heros[i] || (i >= 15 && i <= 18 && e.chapitre >= 1); } if (n > e.equipe) e.equipe = n;  // (les quatre Gardiens sont la des le debut)
}
static Etat Lire(const std::wstring& dos) {  // les quatre emplacements de sauvegarde ; on garde le meilleur de chacun
  Etat e; static const BYTE tete[12] = {0, 0, 0, 0, 2, 0, 0, 0, 0x90, 0x7c, 0x0b, 0};
  for (int k = 0; k < 4; ++k) { std::string s; if (!Octets(dos + L"\\save\\account\\save0" + (wchar_t)(L'0' + k), s) || s.size() != 755712 || memcmp(s.data(), tete, 12)) continue; const BYTE* b = (const BYTE*)s.data(); int c = b[0x4d412] | b[0x4d413] << 8; if (c < 1 || c > 20) continue; e.ok = true; if (c > e.chapitre) e.chapitre = c;
    int n = 0; for (int i = 0; i < 40; ++i) { const BYTE* r = b + 0xe0 + i * 0x1c0; DWORD u; memcpy(&u, r, 4); bool la = u || (i != 9 && r[0x88]); if (!la) continue; ++n; e.heros[i] = true; if (r[0x88] + 1 > e.niveau && (i != 9 || u)) e.niveau = r[0x88] + 1; } if (n > e.equipe) e.equipe = n; }
  return e;
}
static bool Fait(const Succes& s, const Etat& e) { return e.ok && (s.genre == 0 ? e.chapitre >= s.valeur : s.genre == 1 ? e.heros[s.valeur] : s.genre == 2 ? e.equipe >= s.valeur : e.niveau >= s.valeur); }
static int Avance(const Succes& s, const Etat& e) { return s.genre == 0 ? e.chapitre : s.genre == 2 ? e.equipe : s.genre == 3 ? e.niveau : 0; }
// Met la liste a jour avec le fichier et la sauvegarde. Rend les succes gagnes depuis la derniere fois ; *premier : aucun fichier avant (ce qui est deja fait n'est pas « nouveau »).
static std::vector<int> Maj(const std::wstring& dos, std::vector<Succes>& v, Etat& e, bool* premier) {
  std::string t; std::wstring f = dos + L"\\marvel-allies-succes.txt"; *premier = GetFileAttributesW(f.c_str()) == INVALID_FILE_ATTRIBUTES; if (!*premier && !Octets(f, t)) return {};
  for (auto& s : v) { size_t p = ("\n" + t).find("\n" + s.id + "="); s.gagne = p != std::string::npos; if (s.gagne) { size_t a = p + s.id.size() + 1, z = t.find_first_of("\r\n", a); s.date = t.substr(a, z == t.npos ? z : z - a); } }
  e = Lire(dos); Meler(e); std::vector<int> n; SYSTEMTIME q; GetLocalTime(&q); char d[16]; sprintf(d, "%02d/%02d/%04d", q.wDay, q.wMonth, q.wYear); for (size_t i = 0; i < v.size(); ++i) if (!v[i].gagne && Fait(v[i], e)) { v[i].gagne = true; v[i].date = d; n.push_back((int)i); }
  if (!n.empty()) { std::string o; for (auto& s : v) if (s.gagne) o += s.id + "=" + s.date + "\r\n"; std::wstring tmp = f + L".tmp"; HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); DWORD l = 0; if (h != INVALID_HANDLE_VALUE) { bool ok = WriteFile(h, o.data(), (DWORD)o.size(), &l, 0) && l == o.size(); CloseHandle(h); if (ok) MoveFileExW(tmp.c_str(), f.c_str(), MOVEFILE_REPLACE_EXISTING); } }
  return n;
}
}
