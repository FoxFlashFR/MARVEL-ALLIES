// ---------------------------------------------------------------- fermer le jeu : F12 (deux fois), et retour au lanceur
// Le lanceur se ferme quand il demarre un jeu ; on le rouvre donc quand le jeu se termine, quelle que soit la facon : F12, Alt+F4, menu du jeu ou plantage.
namespace fin {
static HWND g_f; static double g_demande = -1;
static void Revenir() {
  static LONG une; if (InterlockedExchange(&une, 1)) return; { char v[4]; if (GetEnvironmentVariableA("FOX_DIRECT", v, 4)) { Journal("jeu : ferme, lance par RecompLauncher"); return; } } wchar_t p[MAX_PATH + 48], d[MAX_PATH]; if (!GetModuleFileNameW(0, p, MAX_PATH)) return; *(wcsrchr(p, L'\\') + 1) = 0; wcscpy(d, p); wcscat(p, L"marvel_ultimate_alliance_bundle.exe");
  STARTUPINFOW s = {}; s.cb = sizeof s; PROCESS_INFORMATION i = {}; wchar_t c[MAX_PATH + 90]; swprintf(c, MAX_PATH + 90, L"\"%ls\" --mua_launcher=true", p);  // sinon « Afficher ce lanceur : Non » relancerait le jeu sans fin
  BOOL ok = CreateProcessW(p, c, 0, 0, FALSE, 0, 0, d, &s, &i); if (ok) { AllowSetForegroundWindow(i.dwProcessId); CloseHandle(i.hThread); CloseHandle(i.hProcess); }
  Journal("jeu : ferme, retour au lanceur (%d)", ok ? 1 : -(int)GetLastError());
}
static BOOL (WINAPI* g_terminer)(HANDLE, UINT); static void (*g_sortir)(int);
static BOOL WINAPI Terminer(HANDLE h, UINT code) { if (h == GetCurrentProcess()) { if (!code && g_images()) { OptMettre("patch_essai", "0"); Journal("jeu : ferme normalement"); } Revenir(); } return g_terminer(h, code); }
static void Sortir(int code) { if (!code && g_images()) OptMettre("patch_essai", "0"); Revenir(); g_sortir(code); }
static int Import(BYTE* m, const char* nom, void* mien, void** orig) {
  auto nt = (IMAGE_NT_HEADERS*)(m + ((IMAGE_DOS_HEADER*)m)->e_lfanew); auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT]; if (!dir.VirtualAddress) return 0;
  for (auto d = (IMAGE_IMPORT_DESCRIPTOR*)(m + dir.VirtualAddress); d->Name; ++d) { if (!d->OriginalFirstThunk) continue; auto a = (ULONGLONG*)(m + d->OriginalFirstThunk); auto t = (void**)(m + d->FirstThunk); for (; *a; ++a, ++t) if (!(*a >> 63) && !strcmp((char*)m + (DWORD)*a + 2, nom)) { *orig = *t; return Poser((BYTE*)t, (BYTE*)&mien, 8); } }
  return 0;
}
// RecompLauncher installe lui-meme chaque version : le lanceur ne cherche pas de mise a jour quand c'est lui qui l'ouvre.
static BOOL WINAPI PasDeMaj(void*, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR) { SetLastError(12029); return FALSE; }
static void SansMaj() { void* v = 0; if (GetEnvironmentVariableA("RECOMPLAUNCHER", 0, 0) > 0) Journal("mises a jour : laissees a RecompLauncher (%d)", Import(g_base, "WinHttpSendRequest", (void*)&PasDeMaj, &v)); }
static void Preparer() { BYTE* rt = (BYTE*)GetModuleHandleW(L"rexruntime.dll"); int n = Import(g_base, "TerminateProcess", (void*)&Terminer, (void**)&g_terminer) + Import(g_base, "_Exit", (void*)&Sortir, (void**)&g_sortir); if (rt) n += Import(rt, "_Exit", (void*)&Sortir, (void**)&g_sortir); Journal("jeu : retour au lanceur a la fermeture (%d)", n); }
static BOOL CALLBACK Trouver(HWND h, LPARAM) { DWORD p; GetWindowThreadProcessId(h, &p); RECT r; if (p != GetCurrentProcessId() || !IsWindowVisible(h) || !GetClientRect(h, &r) || r.right < 300) return TRUE; g_f = h; return FALSE; }
static void Touche(DL* d, float L, float H, double t) {  // appelee a chaque image
  static bool av, lu, oui = true; if (!lu) { lu = true; char v[16]; oui = !(Opt("patch_f12", v, 16) && !strcmp(v, "false")); } if (!oui) return;
  DWORD p = 0; GetWindowThreadProcessId(GetForegroundWindow(), &p); bool la = p == GetCurrentProcessId() && (GetAsyncKeyState(VK_F12) & 0x8000), ap = la && !av; av = la; const double kDelai = 4;
  if (ap) { if (g_demande >= 0 && t - g_demande < kDelai) { g_f = 0; EnumWindows(Trouver, 0); Journal("jeu : F12, fermeture demandee"); if (g_f) PostMessageW(g_f, WM_CLOSE, 0, 0); } g_demande = t; }
  if (g_demande < 0) return; float a = (float)(t - g_demande); if (a >= kDelai) { g_demande = -1; return; }
  ImFont *gr = g_titre ? g_titre : g_gras, *co = g_corps; if (!gr || !co || !d) return; PreparerPoint(d); float e0 = g_e, e = H / 1080 * 1.12f; if (e < .6f) e = .6f; g_e = e;
  S ti = g_fr ? "QUITTER LE JEU ?" : "QUIT THE GAME?", te = g_fr ? "Appuie encore sur F12. Pense à sauvegarder avant !" : "Press F12 again. Remember to save first!"; float sor = a > kDelai - .3f ? (a - (float)kDelai + .3f) / .3f : 0, ou = Souple(a / .22f) * (1 - Souple(sor)), tt = 21 * e, wt = Mesure(co, tt, te).x, hp = 122 * e, gau = 112 * e, W = gau + wt + 62 * e, x = (L - W) * .5f + 16 * e, y = H * .5f - hp * .5f, k = 26 * e;
  if (ou > .01f) {
    float w = W * ou; ImVec2 A(x, y), B(x + w, y + hp), p4[4], q[4]; Biais(d, p4, A, B, k); for (int i = 0; i < 4; ++i) q[i] = {p4[i].x + 8 * e, p4[i].y + 8 * e}; fConvexe(d, q, 4, C(kNoir, .55f)); fConvexe(d, p4, 4, C({.055f, .042f, .085f, .97f})); fClip(d, {x - 4 * e, y}, {x + w - k * .5f, y + hp}, true);
    Trame(d, {x + W * .5f, y}, {x + W - k * 1.05f, y + hp}, g_acc, .34f, 13 * e, 5.2f * e, true); Ecrit(d, co, tt, {x + gau + 1.5f * e, y + 66 * e + 1.5f * e}, C(kNoir), te); Ecrit(d, co, tt, {x + gau, y + 66 * e}, C(kIvoire), te);
    float re = 1 - a / (float)kDelai; oRectF(d, {x + gau, y + 100 * e}, {x + gau + wt, y + 107 * e}, C({1, 1, 1, 1}, .14f), 0, 0); oRectF(d, {x + gau, y + 100 * e}, {x + gau + wt * re, y + 107 * e}, C(kJaune), 0, 0); fDeclip(d); fLignes(d, p4, 4, C(kNoir), ImDrawFlags_Closed, 8 * e); fLignes(d, p4, 4, C(kIvoire), ImDrawFlags_Closed, 3.5f * e);
    if (ou > .5f) TitreBD(d, gr, 42 * e * ou, {x + gau, y + 12 * e}, ti, kJaune, g_acc, 2.8f * e, 1);
  }
  float po = succes::Rebond(a / .3f) * (1 - Souple(sor)); if (po > .02f) { ImVec2 c(x + 34 * e, y + hp * .5f); float r = 50 * e * po, ro = a * .25f, ts = 38 * e * po; Eclat(d, {c.x + 6 * e, c.y + 6 * e}, r * 1.05f, r * 1.5f, 14, ro, C(kNoir, .6f)); Eclat(d, c, r * 1.07f, r * 1.55f, 14, ro, C(kNoir)); Eclat(d, c, r, r * 1.42f, 14, ro, C(g_acc)); Eclat(d, c, r * .86f, r * 1.12f, 14, ro, C(kJaune)); ImVec2 m = Mesure(gr, ts, "F12"); Ecrit(d, gr, ts, {c.x - m.x * .5f, c.y - m.y * .5f}, C(kNoir), "F12"); }
  g_e = e0;
}
}  // namespace fin
