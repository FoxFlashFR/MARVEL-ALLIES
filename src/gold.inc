// Edition Gold en francais : les textes sont remplaces en memoire quand le jeu les charge. Aucun fichier du jeu n'est modifie, et le fichier de traduction ne contient que le francais.
namespace gold {
typedef uint64_t u64; typedef uint32_t u32;
static BYTE* D; static u32 nT, nC; static const u64 *H, *C; static const u32* O; static const char* S; static u32 nS, ici; static void (*Vrai)(void*, BYTE*); static u32 (*Alloc)(u32); static volatile long faits, manques;
static u64 Hash(const BYTE* s, u64 h = 0xcbf29ce484222325ull) { for (; *s; ++s) h = (h ^ *s) * 0x100000001b3ull; return h; }
static BYTE* A(BYTE* b, u32 a) { return b + a + (a >= 0xe0000000u ? 0x1000 : 0); }
static u32 L(BYTE* b, u32 a) { u32 v; memcpy(&v, A(b, a), 4); return __builtin_bswap32(v); }
static int Cherche(const u64* t, u32 n, u64 h) { u32 a = 0, z = n; while (a < z) { u32 m = (a + z) / 2; if (t[m] < h) a = m + 1; else z = m; } return a < n && t[a] == h ? (int)a : -1; }
static bool Charger(const wchar_t* p) {  // « MAG1 », nombre de textes, nombre de champs, taille ; champs ; empreintes ; positions ; textes
  HANDLE f = CreateFileW(p, GENERIC_READ, 1, 0, OPEN_EXISTING, 0, 0); if (f == INVALID_HANDLE_VALUE) return false; DWORD t = GetFileSize(f, 0), n = 0; D = (BYTE*)VirtualAlloc(0, t + 16, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); bool ok = D && ReadFile(f, D, t, &n, 0) && n == t; CloseHandle(f);
  u32 e[4]; if (!ok || t < 16) return false; memcpy(e, D, 16); if (e[0] != 0x3147414d || 16ull + 8ull * e[2] + 12ull * e[1] + e[3] != t) return false;
  nT = e[1]; nC = e[2]; nS = e[3]; C = (u64*)(D + 16); H = C + nC; O = (u32*)(H + nT); S = (char*)(O + nT); return nT && nS;
}
static void Reste(const char* t) {  // pour trouver ce qui resterait en anglais : note dans le journal les phrases qui n'ont pas de traduction
  static volatile long n; static const char* const m[] = {" the ", " you ", " and ", " is ", " to ", " your ", " of ", "The ", "You "}; if (n > 150 || strstr(t, "Memory") || strstr(t, "MEMORY") || strstr(t, "UT:") || *t == '@' || *t == '!') return; for (auto x : m) if (strstr(t, x)) { if (InterlockedIncrement(&n) <= 150) Journal("gold : sans francais : %.120s", t); return; }
}
static void Convertir(BYTE* ctx, BYTE* b) {
  u32 o = *(u32*)ctx; Vrai(ctx, b); if (!o) return; u32 t = L(b, o); if (!t) return;
  if (!ici) { u32 z = Alloc(nS); if (!z) return; memcpy(A(b, z), S, nS); ici = z; Journal("gold : %u textes francais prets (0x%08x)", nT, z); }
  u32 p = t + 8, fin = L(b, p); int g = 0; if (fin < p || fin - p > 0x4000000) return;
  while (p + 16 <= fin) {
    u32 nom = L(b, p), n = L(b, p + 12); if (n > (fin - p) / 8) break; u64 hn = Hash((BYTE*)".", Hash(A(b, nom)));
    for (u32 i = 0; i < n; ++i) { u32 q = p + 16 + 8 * i; if (Cherche(C, nC, Hash(A(b, L(b, q)), hn)) < 0) continue; int k = Cherche(H, nT, Hash(A(b, L(b, q + 4)))); if (k < 0) { Reste((char*)A(b, L(b, q + 4))); continue; } u32 v = __builtin_bswap32(ici + O[k]); memcpy(A(b, q + 4), &v, 4); ++g; }
    p += 16 + 8 * n;
  }
  InterlockedExchangeAdd(&faits, g);
}
static DWORD WINAPI Compte(void*) { long v = 0; for (;;) { Sleep(20000); if (faits != v) { v = faits; Journal("gold : %ld textes traduits", v); } } }
static bool Voulu() { char v[8]; return !Opt("gold_langue", v, 8) || strcmp(v, "en"); }  // francais tant que personne n'a choisi l'anglais
}
namespace archive { static void Installer(); }
namespace gold {
static void Francais() {
  wchar_t p[MAX_PATH + 40]; CheminPatch(p, L"gold-fr.dat"); if (!Charger(p)) { Journal("gold : traduction absente ou abimee, textes en anglais"); return; }
  HMODULE r = GetModuleHandleW(L"rexruntime.dll"); Alloc = r ? (u32(*)(u32))(void*)GetProcAddress(r, "?ExAllocatePool_entry@xboxkrnl@kernel@rex@@YAII@Z") : 0; if (!Alloc) { Journal("gold : moteur inconnu, textes en anglais"); return; }
  Vrai = (void (*)(void*, BYTE*))(void*)(g_base + 0x21c310); static const BYTE deb[] = {0x56, 0x57, 0x53, 0x48, 0xb8, 0xff, 0xff}; const BYTE f1[] = {0x3c, 0x66, 0x0f, 0x92}, *a1 = g_base + 0xee256c, *a2 = g_base + 0x2551d90; int32_t d = 0x21c310 - 0x1695dda; char o[6]; o[0] = (char)0xe8; memcpy(o + 1, &d, 4); o[5] = (char)g_base[0x1695dda];
  if (memcmp(g_base + 0x21c310, deb, sizeof deb) || memcmp(a1, f1, 4) || memcmp(a2, f1, 4) || !Detourner(0x1695dd5, o, (void*)&Convertir)) { Journal("gold : version du jeu inconnue, textes en anglais"); return; }
  {  // « EXIT GAME », la ligne que le portage ajoute au menu principal, est ecrite dans son code
    IMAGE_NT_HEADERS* n = (IMAGE_NT_HEADERS*)(g_base + ((IMAGE_DOS_HEADER*)g_base)->e_lfanew); IMAGE_SECTION_HEADER* t = IMAGE_FIRST_SECTION(n); BYTE *a = g_base + t->VirtualAddress, *z = a + t->Misc.VirtualSize - 16; int f = 0; const BYTE q[] = {'Q', 'U', 'I', 'T', 'T', 'E', 'R', 0};
    for (BYTE* p = a; p < z; ++p) { p = (BYTE*)memchr(p, 'E', z - p); if (!p) break; if (!memcmp(p, "EXIT GAM", 8)) f += Poser(p, q, 8), p += 7; } Journal("gold : « Quitter » au menu (%d)", f); }
  const BYTE e = 'e'; bool ok = Poser((BYTE*)a1 + 1, &e, 1) && Poser((BYTE*)a2 + 1, &e, 1);  // « Ceinture de X » au lieu de « X Ceinture » : le jeu sait inverser, on lui dit que l'anglais compte comme le francais
  if (HANDLE t = CreateThread(0, 0, Compte, 0, 0, 0)) CloseHandle(t);
  archive::Installer(); Journal("gold : traduction en place (%d)", ok);
}
}
