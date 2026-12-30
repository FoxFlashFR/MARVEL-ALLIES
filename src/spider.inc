// Spider-Man: Friend or Foe : le programme de l'edition Gold sert de moteur, on lui donne en memoire le code converti de ce jeu (spiderman.dll) et sa fiche d'identite.
namespace spider {
static bool Texte(uint32_t rva, const char* s) { struct { const char* p; uint64_t n; } v = {s, strlen(s)}; return Poser(g_base + rva, (BYTE*)&v, 16); }
static const char* Titre() { return g_fr ? "SPIDER-MAN - ALLI\u00c9 OU ENNEMI" : "SPIDER-MAN - FRIEND OR FOE"; }  // le titre francais officiel, celui de l'ecran d'accueil du jeu
template <class T> static bool Val(uint32_t rva, T v) { return Poser(g_base + rva, (BYTE*)&v, sizeof v); }
static wchar_t g_cmdW[4096]; static char g_cmdA[8192]; static LPWSTR WINAPI CmdW() { return g_cmdW; } static LPSTR WINAPI CmdA() { return g_cmdA; }
static int Importe(BYTE* m, const char* nom, void* mien, void** orig);
static const wchar_t* const kReg = L"user_data\\spiderman\\game_settings.toml";
static const char* Large() { DEVMODEW d = {}; d.dmSize = sizeof d; if (!EnumDisplaySettingsW(0, ENUM_CURRENT_SETTINGS, &d) || !d.dmPelsHeight) return 0; float r = (float)d.dmPelsWidth / d.dmPelsHeight; return r > 3.3f && r < 3.8f ? "\"32:9\"" : r > 2.2f && r < 2.5f ? "\"21:9\"" : 0; }
// Le jeu dessine toujours en 1280x720 ; en ultrawide on elargit son champ de vision au format exact de l'ecran, et l'image est etalee dessus : les proportions sont justes.
static float Format() {
  char v[16]; int a = 0, b = 0; if (!Reglage(kReg, "mua_aspect_ratio", v, 16) && !Reglage(kComm, "mua_aspect_ratio", v, 16)) return 0; if (sscanf(v, "%d:%d", &a, &b) != 2 || b <= 0 || a * 9 <= b * 16) return 0;
  bool plein = Reglage(kReg, "fullscreen", v, 16) || Reglage(kComm, "fullscreen", v, 16) ? !strcmp(v, "true") : false; float r = (float)a / b; if (a == 21) r = 64 / 27.f; if (plein) { DEVMODEW d = {}; d.dmSize = sizeof d; if (EnumDisplaySettingsW(0, ENUM_CURRENT_SETTINGS, &d) && d.dmPelsHeight) r = (float)d.dmPelsWidth / d.dmPelsHeight; } else { char w[16], h[16]; if ((Reglage(kReg, "window_width", w, 16) || Reglage(kComm, "window_width", w, 16)) && (Reglage(kReg, "window_height", h, 16) || Reglage(kComm, "window_height", h, 16)) && atoi(h) > 0) r = (float)atoi(w) / atoi(h); }
  return r > 1.85f && r < 4 ? r : 0;
}
static bool g_anglais; static float g_fmt; static bool Bits(BYTE* p, uint32_t de, uint32_t vers) {  // nombre gros-boutiste dans la memoire du jeu, change seulement s'il vaut bien « de »
  uint32_t v; SIZE_T n; de = __builtin_bswap32(de); vers = __builtin_bswap32(vers); if (!ReadProcessMemory(GetCurrentProcess(), p, &v, 4, &n) || v != de) return false; DWORD o; if (!VirtualProtect(p, 4, PAGE_READWRITE, &o)) return false; *(volatile uint32_t*)p = vers; DWORD x; if (o != PAGE_READWRITE) VirtualProtect(p, 4, o, &x); return true;
}
static bool Drapeau(const char* k, const char* v) { static auto F = (bool (*)(Vue*, Vue*))(void*)GetProcAddress(GetModuleHandleW(L"rexruntime.dll"), "?SetFlagByName@cvar@rex@@YA_NV?$basic_string_view@DU?$char_traits@D@std@@@std@@0@Z"); Vue a = {k, strlen(k)}, b = {v, strlen(v)}; return F && F(&a, &b); }
static void Textes(BYTE* m) {  // note quel fichier de textes le jeu a vraiment ouvert
  static const char* n[] = {"anglais", "francais", "allemand", "espagnol", "italien", "japonais", "anglais (Europe)"}; for (int i = 0; i < 600; ++i, Sleep(500)) { uint32_t o, l; SIZE_T k; if (!ReadProcessMemory(GetCurrentProcess(), m + 0x825304FCull, &o, 4, &k) || !(o = __builtin_bswap32(o)) || !ReadProcessMemory(GetCurrentProcess(), m + o, &l, 4, &k) || !l || !ReadProcessMemory(GetCurrentProcess(), m + o + 12, &l, 4, &k)) continue; l = __builtin_bswap32(l); Journal("spiderman : textes du jeu en %s", l < 7 ? n[l] : "?"); return; }
}
static DWORD WINAPI Elargir(void*) {  // le format 16:9 du jeu (0x824FCB6C) sert a sa seule valeur de champ de vision (0x82542E28) : camera et decor visible
  HMODULE r = GetModuleHandleW(L"rexruntime.dll"); BYTE*** g = r ? (BYTE***)(void*)GetProcAddress(r, "?global_handler_@MMIOHandler@runtime@rex@@1PEAV123@EA") : 0; if (!g) { Journal("spiderman : memoire du jeu introuvable, image en 16:9"); return 0; }
  uint32_t v; float f = g_fmt > 0 ? g_fmt : 16 / 9.f; memcpy(&v, &f, 4); if (g_fmt <= 0) v = 0x3fe38e39; bool a = false;
  for (int i = 0; i < 24000; ++i) {
    BYTE* m = *g ? (*g)[1] : 0; if (m) {
      if (!a && Bits(m + 0x824FCB6Cull, 0x3fe38e39, v)) { a = true; int n = Drapeau("video_mode_width", "1280") + Drapeau("video_mode_height", "720") + Drapeau("present_letterbox", g_fmt > 0 ? "false" : "true");
        // Le disque europeen vendu en France (EU_FIGS) contient l'anglais mais ne le propose jamais : pour lui, « anglais » veut dire francais. On lui fait prendre la voie du disque anglais (EU_UK).
        if (g_anglais) { bool o = Bits(m + 0x8201E504ull, 0x45555f55, 0x45555f46) && Bits(m + 0x8201E508ull, 0x4b000000, 0x49475300); Journal("spiderman : disque passe en anglais (%d)", o); } Journal("spiderman : image 1280x720 %s (%d)", g_fmt > 0 ? "elargie a l'ecran" : "en 16:9", n); if (g_fmt <= 0) { Textes(m); return 0; } }
      SIZE_T n; uint32_t w; if (a && ReadProcessMemory(GetCurrentProcess(), m + 0x82542E28ull, &w, 4, &n) && (__builtin_bswap32(w) == v || Bits(m + 0x82542E28ull, 0x3fe38e39, v))) { Journal("spiderman : champ de vision elargi"); Textes(m); return 0; } }
    Sleep(i < 4000 ? 5 : 50); }
  return 0;
}
#include "vues.inc"
// Les reglages que le programme pose en demarrant : la 3D de ce jeu est rangee comme celle de la Gold Edition (deux moities, 2x), et son image reste en 1280x720.
static bool (*g_vraiRegle)(Vue*, Vue*);
static bool Regle(Vue* k, Vue* v) {
  auto Est = [&](const char* n) { return k->n == strlen(n) && !memcmp(k->p, n, k->n); }; static Vue p = {"mua1-gold", 9}, l = {"1280", 4}, h = {"720", 3};
  return g_vraiRegle(k, Est("d3d12_scene_profile") ? &p : Est("video_mode_width") ? &l : Est("video_mode_height") ? &h : v);
}
static bool Preparer() {
  const uint32_t G = 0x2c9cf68, P = 0x2c9d738, I = 0x2c84840;
  if (memcmp(*(char**)(g_base + G), "mua1-gold", 9) || *(uint32_t*)(g_base + P + 0x20) != 0x415607DA || *(uint32_t*)(g_base + I + 8) != 0x82000000) { Journal("spiderman : version du moteur inconnue"); return false; }
  wchar_t p[MAX_PATH + 40]; CheminPatch(p, L"spiderman.dll"); HMODULE m = LoadLibraryW(p); const BYTE* c = m ? (BYTE*)(void*)GetProcAddress(m, "PPCImageConfig") : 0; if (!c) { Journal("spiderman : code du jeu introuvable (%lu)", GetLastError()); return false; }
  bool ok = Poser(g_base + I, c, 48);
  ok &= Poser((BYTE*)*(char**)(g_base + G), (const BYTE*)"spiderman", 9);  // cle, dossier du jeu et profil d'image
  ok &= Texte(G + 0x10, "Spider-Man: Friend or Foe") && Texte(G + 0x20, Titre()) && Texte(G + 0x30, "SPIDER-MAN") && Texte(G + 0x40, "Xbox 360 disc") && Texte(G + 0x60, "") && Texte(G + 0x78, "marvel_ultimate_alliance_spiderman") && Texte(G + 0x88, "spiderman");
  ok &= Texte(P + 0x10, "Spider-Man: Friend or Foe") && Val<uint32_t>(P + 0x20, 0x415607FA) && Val<uint32_t>(P + 0x24, 0x1ED4D259) && Texte(P + 0x28, "rhinoz.exe") && Val<uint64_t>(P + 0x38, 5513216) && Texte(P + 0x40, "80FF86B3FD18983E010E328360BA7FA584A8455A10146E7925BCCD752B37B0B8") && Texte(P + 0x50, "") && Val<uint64_t>(P + 0x60, 4000000000ull);
  // langue du jeu (voix comprises) et format d'image : donnes comme des options de demarrage, avant que le programme lise les siennes
  char l[8]; bool en = Opt("spider_langue", l, 8) && !strcmp(l, "en"); float fmt = Format(); g_fmt = fmt; g_anglais = en; if (HANDLE t = CreateThread(0, 0, Elargir, 0, 0, 0)) CloseHandle(t); Journal("spiderman : format %.3f", fmt > 0 ? fmt : 16 / 9.f); const wchar_t* w0 = GetCommandLineW(); size_t n0 = wcslen(w0);
  if (n0 + 90 < 4096) { static void *o1, *o2; swprintf(g_cmdW, 4096, L"%ls --user_language=%d", w0, en ? 1 : 4); WideCharToMultiByte(CP_ACP, 0, g_cmdW, -1, g_cmdA, 8192, 0, 0); int a = Importe(g_base, "GetCommandLineW", (void*)&CmdW, &o1) + (GetModuleHandleW(L"rexruntime.dll") ? Importe((BYTE*)GetModuleHandleW(L"rexruntime.dll"), "GetCommandLineW", (void*)&CmdW, &o1) : 0) + Importe(g_base, "GetCommandLineA", (void*)&CmdA, &o2); Journal("spiderman : langue %s (%d)", en ? "anglais" : "francais", a); }
  { char up[32] = "off", mo[16] = "rov"; if (!Reglage(kReg, "mua_upscaler", up, 32)) Reglage(kComm, "mua_upscaler", up, 32); Reglage(kComm, "render_target_path_d3d12", mo, 16); bool ups = !strcmp(up, "dlss") || !strcmp(up, "fsr3"); Journal("spiderman : agrandissement %s, moteur %s", up, mo); if (ups && !strcmp(mo, "rtv")) { g_pont = true; pont::g_pas = 640; pont::Preparer(); if (HANDLE t = CreateThread(0, 0, Module, 0, 0, 0)) CloseHandle(t); } }
  { int n = Importe(g_base, "?SetFlagByName@cvar@rex@@YA_NV?$basic_string_view@DU?$char_traits@D@std@@@std@@0@Z", (void*)&Regle, (void**)&g_vraiRegle); Journal("spiderman : reglages de depart suivis (%d)", n); }
  vues::Installer(c); Journal("spiderman : code du jeu en place (%d)", ok); return ok;
}

// --- dans le lanceur : il n'a que trois places. Spider-Man prend celle de MUA 1 ; passer de l'un a l'autre rouvre le lanceur.
static bool g_manque; static volatile bool g_trouve; static volatile LONG g_cherche; static bool g_ici;  // Spider-Man occupe la premiere place
static bool Existe(const wchar_t* f) { wchar_t p[MAX_PATH + 60]; GetModuleFileNameW(g_moi, p, MAX_PATH); wcscpy(wcsrchr(p, L'\\') + 1, f); return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static void JeuChoisi(const char* de, const char* vers) {  // change « mua_game » dans les reglages avant que le lanceur les lise
  wchar_t p[MAX_PATH + 60]; GetModuleFileNameW(g_moi, p, MAX_PATH); wcscpy(wcsrchr(p, L'\\') + 1, L"user_data\\settings.toml"); HANDLE h = CreateFileW(p, GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return; std::string b(GetFileSize(h, 0), 0); DWORD n; ReadFile(h, &b[0], (DWORD)b.size(), &n, 0); CloseHandle(h);
  size_t i = b.find("mua_game"); while (i != std::string::npos && ((i && b[i - 1] != '\n') || (b[i + 8] != ' ' && b[i + 8] != '='))) i = b.find("mua_game", i + 1); if (i == std::string::npos) { if (de) return; b = std::string("mua_game = \"") + vers + "\"\n" + b; } else { size_t a = b.find('"', i), z = a == std::string::npos ? a : b.find('"', a + 1); if (z == std::string::npos || (de && b.substr(a + 1, z - a - 1) != de)) return; b.replace(a + 1, z - a - 1, vers); }
  h = CreateFileW(p, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return; WriteFile(h, b.data(), (DWORD)b.size(), &n, 0); CloseHandle(h);
}
extern "C" { BYTE* g_vue; void* g_ongletsVrais; void OngletsRelais(); }
__asm__(".text\n.globl OngletsRelais\nOngletsRelais:\n mov %rcx, g_vue(%rip)\n jmp *g_ongletsVrais(%rip)\n");
// Les deux visages de la premiere place : les morceaux de la memoire du lanceur qui changent entre MUA 1 et Spider-Man. On passe de l'un a l'autre sur place, sans rouvrir quoi que ce soit.
static struct Zone { uint32_t rva, n; BYTE mua[0xb0], spi[0xb0]; } g_z[] = {{0x36fac8 + 8, 0xa8, {}, {}}, {0x3703d0 + 0x10, 0x58, {}, {}}, {0x244729, 12, {}, {}}, {0x24c70c, 6, {}, {}}}; static bool g_zones; static int g_change;
static bool Basculer(bool spi) { bool ok = g_zones; if (ok) for (auto& z : g_z) ok &= Poser(g_base + z.rva, spi ? z.spi : z.mua, z.n); return ok; }
static bool Visages() {
  const uint32_t G = 0x36fac8, P = 0x3703d0; for (auto& z : g_z) memcpy(z.mua, g_base + z.rva, z.n);
  bool ok = Texte(G + 8, "spiderman") && Texte(G + 0x18, "Spider-Man: Friend or Foe") && Texte(G + 0x28, Titre()) && Texte(G + 0x38, "SPIDER-MAN") && Texte(G + 0x80, "marvel_ultimate_alliance_spiderman") && Texte(G + 0x90, "spiderman") && Val<uint32_t>(G + 0x7c, 0xef) && Val<uint32_t>(G + 0xac, 15);
  ok &= Texte(P + 0x10, "Spider-Man: Friend or Foe") && Val<uint32_t>(P + 0x20, 0x415607FA) && Val<uint32_t>(P + 0x24, 0x1ED4D259) && Texte(P + 0x28, "rhinoz.exe") && Val<uint64_t>(P + 0x38, 5513216) && Texte(P + 0x40, "80FF86B3FD18983E010E328360BA7FA584A8455A10146E7925BCCD752B37B0B8") && Texte(P + 0x50, "") && Val<uint64_t>(P + 0x60, 4000000000ull);
  // Le lanceur reconnait les disques avec des numeros ecrits dans son code, pas dans la table : on lui presente ce disque-ci comme celui de la premiere place, et le vrai MUA 1 comme un inconnu.
  static const struct { uint32_t rva, n; BYTE v[12]; } L[] = {{0x244729, 12, {0x8b, 0x8d, 0xdc, 0x01, 0, 0, 0x8b, 0x85, 0xe0, 0x01, 0, 0}}, {0x24c70c, 6, {0x8b, 0x4d, 0xa0, 0x8b, 0x45, 0xa4}}};
  static const BYTE suite[] = {0x81, 0xf9, 0xfa, 0x07, 0x56, 0x41, 0x75, 0x12, 0x3d, 0x59, 0xd2, 0xd4, 0x1e, 0x75, 0x1a, 0xb9, 0xda, 0x07, 0x56, 0x41, 0xb8, 0x25, 0x84, 0x84, 0x26, 0xc3, 0x81, 0xf9, 0xda, 0x07, 0x56, 0x41, 0x75, 0x07, 0x3d, 0x25, 0x84, 0x84, 0x26, 0x74, 0x01, 0xc3, 0x31, 0xc9, 0xc3};
  BYTE* c = Proche(g_base); for (auto& l : L) { BYTE* o = g_base + l.rva; if (!c || memcmp(o, l.v, l.n)) { ok = false; continue; } memcpy(c, l.v, l.n); memcpy(c + l.n, suite, sizeof suite); BYTE v[12]; memset(v, 0x90, 12); v[0] = 0xe8; int32_t r = (int32_t)(c - (o + 5)); memcpy(v + 1, &r, 4); ok &= Poser(o, v, l.n); c += 80; }
  if (ok) for (auto& z : g_z) memcpy(z.spi, g_base + z.rva, z.n);
  g_zones = ok; if (!ok) for (auto& z : g_z) Poser(g_base + z.rva, z.mua, z.n); return ok;
}
static void Lanceur() {
  if (!Existe(L"marvel-allies\\spiderman.dll")) { g_quatre = 1; g_manque = true; JeuChoisi("spiderman", "mua1"); return; }  // l'onglet est la quand meme : cliquer dessus va chercher le module
  { wchar_t a[MAX_PATH + 60], b[MAX_PATH + 60]; GetModuleFileNameW(g_moi, a, MAX_PATH); wcscpy(b, a); wcscpy(wcsrchr(a, L'\\') + 1, L"marvel_ultimate_alliance_mua1_gold.exe"); wcscpy(wcsrchr(b, L'\\') + 1, L"marvel_ultimate_alliance_spiderman.exe"); WIN32_FILE_ATTRIBUTE_DATA x, y;
    if (GetFileAttributesExW(a, GetFileExInfoStandard, &x) && (!GetFileAttributesExW(b, GetFileExInfoStandard, &y) || x.nFileSizeLow != y.nFileSizeLow || CompareFileTime(&x.ftLastWriteTime, &y.ftLastWriteTime))) Journal("spiderman : programme prepare (%d)", CopyFileW(a, b, FALSE)); }
  if (!Existe(L"marvel_ultimate_alliance_spiderman.exe")) return;
  const uint32_t G = 0x36fac8, P = 0x3703d0; if (memcmp(*(char**)(g_base + G + 8), "mua1", 5) || *(uint32_t*)(g_base + P + 0x20) != 0x415607DA) { Journal("spiderman : lanceur inconnu"); return; }
  char v[8]; g_ici = Opt("jeu_spider", v, 8) ? !strcmp(v, "1") : !Existe(L"game\\mua1\\default.xex"); { const wchar_t* c = GetCommandLineW(); /* lance par RecompLauncher sur un jeu precis */ if (wcsstr(c, L"--fox_spiderman")) g_ici = true; else if (wcsstr(c, L"--mua_game=mua1 ")) g_ici = false; } g_quatre = g_ici ? 2 : 1; JeuChoisi("spiderman", "mua1"); { char a[16]; if (!Opt("spider_format_pose", a, 16)) { OptMettre("spider_format_pose", "1"); const char* l = Large(); if (l && !Reglage(kReg, "mua_aspect_ratio", a, 16) && !Reglage(kComm, "mua_aspect_ratio", a, 16)) Journal("spiderman : format %s (%d)", l, Regler(kReg, "mua_aspect_ratio", l)); } }
  g_ongletsVrais = g_base + 0x18dd0; static bool relais = Detourner(0x18345, "\xe8\x86\x0a\0\0\xf3", (void*)&OngletsRelais); bool ok = relais && Visages(); if (ok && !g_ici) ok = Basculer(false); if (!ok) { g_ici = false; g_quatre = 0; }
  Journal("spiderman : onglet en place (%d)", ok);
}
static DWORD WINAPI Chercher(void*) {
  wchar_t v[MAX_PATH + 40], ici[MAX_PATH]; CheminPatch(v, L"spiderman.dll"); GetModuleFileNameW(0, ici, MAX_PATH); *wcsrchr(ici, L'\\') = 0; bool ok = module::Trouver(ici, v);
  while (!ok) {
    wchar_t f[1024] = {}; OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = g_sonFen; o.lpstrFile = f; o.nMaxFile = 1024; o.lpstrTitle = g_fr ? L"Spider-Man : choisis le fichier spiderman.module" : L"Spider-Man: choose the file spiderman.module"; o.lpstrFilter = L"spiderman.module\0*spiderman*.*;*.module\0"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_HIDEREADONLY;
    auto Ouvrir = (BOOL(WINAPI*)(OPENFILENAMEW*))(void*)GetProcAddress(LoadLibraryW(L"comdlg32.dll"), "GetOpenFileNameW"); if (!Ouvrir || !Ouvrir(&o)) break; if ((ok = module::Prendre(f, v))) break;
    if (MessageBoxW(g_sonFen, g_fr ? L"Ce n'est pas le bon fichier, ou il s'est mal t\u00e9l\u00e9charg\u00e9. Il faut spiderman.module, le dernier re\u00e7u." : L"This is not the right file, or the download is damaged. The latest spiderman.module is needed.", L"MARVEL ALLIES", MB_RETRYCANCEL | MB_ICONWARNING) != IDRETRY) break;
  }
  Journal("spiderman : module %s", ok ? "installe" : "absent"); if (ok) { g_manque = false; g_trouve = true; } InterlockedExchange(&g_cherche, 0); return 0;
}
// Appele pendant le dessin des onglets, la ou le lanceur change lui-meme de jeu. D'abord « Sauver » (rien n'est perdu), puis on change de visage, on fait relire les reglages et on laisse le lanceur choisir la place 1.
static void Nommer(BYTE* c, const char* t) { size_t n = strlen(t), cap = *(size_t*)(c + 24); if (n > cap) return; char* q = cap >= 16 ? *(char**)c : (char*)c; memcpy(q, t, n + 1); *(size_t*)(c + 16) = n; }
// Les reglages de depart viennent de la memoire du lanceur, qui les a modifies pour sa propre fenetre (plein ecran...). Pendant la relecture, on lui rend ceux qu'il avait.
static std::map<std::string, std::string> g_reg; static void* g_vraiLire;
static std::string Mot(BYTE* c) { return std::string(*(size_t*)(c + 24) >= 16 ? *(char**)c : (char*)c, *(size_t*)(c + 16)); }
static void Noter(BYTE* n) { if (!n || n[0x19]) return; Noter(*(BYTE**)n); g_reg[Mot(n + 0x20)] = Mot(n + 0x40); Noter(*(BYTE**)(n + 16)); }
static void* LireRegle(BYTE* r, Vue* k) {
  auto i = g_reg.find(std::string(k->p, k->n)); if (i == g_reg.end()) return ((void* (*)(void*, void*))g_vraiLire)(r, k); size_t n = i->second.size(); char* q = (char*)r; memset(r, 0, 32); *(size_t*)(r + 16) = n; *(size_t*)(r + 24) = 15;
  if (n > 15) { q = ((char* (*)(size_t))(void*)(g_base + 0x31db00))((n | 15) + 1); *(char**)r = q; *(size_t*)(r + 24) = n | 15; } memcpy(q, i->second.c_str(), n + 1); return r;
}
static bool Relire(BYTE* r) {
  BYTE* t = g_base + 0x324000; if (t[0] != 0xff || t[1] != 0x25) return false; void** c = (void**)(t + 6 + *(int32_t*)(t + 2)); g_reg.clear(); Noter(*(BYTE**)(*(BYTE**)(r + 0x98) + 8)); if (g_reg.empty()) return false;
  g_vraiLire = *c; void* m = (void*)&LireRegle; if (!Poser((BYTE*)c, (BYTE*)&m, 8)) return false; ((void (*)(void*, void*, void*))(void*)(g_base + 0x29aca0))(r, r + 0x48, r + 0x68); Poser((BYTE*)c, (BYTE*)&g_vraiLire, 8); return true;
}
static void Changer() {
  if (!g_change) return; if (g_change == 1) g_padSauver = true; if (++g_change < 5) return; g_change = 0; BYTE* x = g_vue; if (!x) return; BYTE* cb = *(BYTE**)(x + 0x438); if (!cb || (*(BYTE***)cb)[2] != g_base + 0x26fc00) { Journal("spiderman : onglets inconnus"); return; }
  BYTE* d = *(BYTE**)(cb + 8); if (*(BYTE**)(d + 0x8c8) != x || *(int*)(d + 0x6a8) == 1 || g_occupe) return; BYTE* r = *(BYTE**)(d + 0x688); if (!Basculer(!g_ici)) { Basculer(g_ici); return; } g_ici = !g_ici; g_quatre = g_ici ? 2 : 1; OptMettre("jeu_spider", g_ici ? "1" : "0");
  BYTE* o = *(BYTE**)(x + 0x3a8); Nommer(o, g_ici ? Titre() : "MARVEL ULTIMATE ALLIANCE"); Nommer(o + 32, g_ici ? "SPIDER-MAN" : "MUA 1");
  if (!Relire(r)) Journal("spiderman : reglages non relus"); int* sel = (int*)(d + 0x690); if (!*sel) *sel = 1; int z = 0; ((void (*)(void*, int*))(void*)(g_base + 0x26fc00))(cb, &z); Journal("spiderman : place 1 = %s", g_ici ? "Spider-Man" : "MUA 1");
}
static void Retitrer() {  // langue changee en route : le nom de l'onglet suit
  static int fr = -1; if (!g_zones || !g_vue || fr == (int)g_fr) return; fr = g_fr; struct { const char* p; uint64_t n; } v = {Titre(), strlen(Titre())}; memcpy(g_z[0].spi + 0x20, &v, 16);
  if (g_ici) Texte(0x36fac8 + 0x28, Titre()), Nommer(*(BYTE**)(g_vue + 0x3a8), Titre());
}
static void Suivre() {  // une fois par image : clic sur l'onglet de l'autre jeu
  Retitrer();
  if (g_manque && g_quatreClic) { g_quatreClic = false; if (!g_occupe && !InterlockedExchange(&g_cherche, 1)) { if (HANDLE t = CreateThread(0, 0, Chercher, 0, 0, 0)) CloseHandle(t); else g_cherche = 0; } return; }
  if (g_trouve) { g_trouve = false; OptMettre("jeu_spider", "0"); Lanceur(); g_quatreClic = true; }
  if (g_quatreClic) { g_quatreClic = false; if (!g_occupe && g_zones && !g_change) g_change = 1; }
}
}
