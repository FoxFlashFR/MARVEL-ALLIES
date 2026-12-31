// ---------------------------------------------------------------- les parties (sauvegardes) : copie automatique dans Documents\MARVEL ALLIES\Parties, et remise en un clic
// Une copie = un .zip par jour (parties-2026-12-28.zip) avec les parties, profils et succes de tous les jeux ; ni DLC, ni cache, ni reglages. Rien n'est jamais efface.
namespace parties {
typedef std::wstring W; static const wchar_t* const kJeux[] = {L"mua1", L"mua1_gold", L"mua2", L"spiderman"};
static volatile LONG g_travail, g_etat; static volatile double g_quand = -99; static CRITICAL_SECTION g_cs; static std::string g_derniere; static volatile bool g_pret; static HWND g_fen;  // etat : 1 copie faite, 2 rien a copier, 3 rate, 4 parties remises, 5 mauvais fichier
struct Fich { W c; std::string z; uint64_t t; DWORD n; };
static W Donnees() { wchar_t p[MAX_PATH]; GetModuleFileNameW(g_moi, p, MAX_PATH); *wcsrchr(p, L'\\') = 0; return W(p) + L"\\user_data"; }
static bool AvecRL() { static int v = -1; if (v < 0) v = GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA", 0, 0) > 0; return v > 0; }  // ouvert par RecompLauncher : tout reste dans le dossier du jeu
static W Dossier() { wchar_t p[1024]; if (AvecRL() && GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA", p, 1024) - 1 < 1000) return W(p) + L"\\Parties"; DWORD t = sizeof p; if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\User Shell Folders", L"Personal", RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, 0, p, &t)) ExpandEnvironmentStringsW(L"%USERPROFILE%\\Documents", p, 1024); return W(p) + L"\\MARVEL ALLIES\\Parties"; }
static bool Partie(const std::string& z) {  // seulement ce qui est a la joueuse : contenus de type 1 (parties), profil, succes
  return z.find("/00000001/") != z.npos || z.find("/profile/") != z.npos || z.find("/achievements/") != z.npos;
}
static void Lister(const W& d, const std::string& z, int prof, std::vector<Fich>& v) {
  WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((d + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE) return;
  do { if (f.cFileName[0] == L'.' || f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue; char b[400]; if (!WideCharToMultiByte(CP_UTF8, 0, f.cFileName, -1, b, sizeof b, 0, 0)) continue; std::string q = z + "/" + b; W c = d + L"\\" + f.cFileName;
    if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (prof) Lister(c, q, prof - 1, v); } else if (Partie(q) && !f.nFileSizeHigh && f.nFileSizeLow < 64u << 20 && v.size() < 5000) v.push_back({c, q, (uint64_t)f.ftLastWriteTime.dwHighDateTime << 32 | f.ftLastWriteTime.dwLowDateTime, f.nFileSizeLow}); } while (FindNextFileW(h, &f)); FindClose(h);
}
static std::vector<Fich> Tout() { std::vector<Fich> v; for (auto j : kJeux) { char b[40]; WideCharToMultiByte(CP_UTF8, 0, j, -1, b, 40, 0, 0); Lister(Donnees() + L"\\" + j, b, 8, v); } return v; }
static bool Vraie(const std::vector<Fich>& v) { for (auto& f : v) if (f.z.find("/00000001/") != f.z.npos && f.z.find("/Headers/") == f.z.npos) return true; return false; }  // au moins une partie, pas juste un profil vide
static bool Lire(const W& c, std::string& s) { HANDLE h = CreateFileW(c.c_str(), GENERIC_READ, 7, 0, OPEN_EXISTING, 0, 0); if (h == INVALID_HANDLE_VALUE) return false; DWORD n = GetFileSize(h, 0), l = 0; s.assign(n, 0); bool ok = n < 512u << 20 && ReadFile(h, &s[0], n, &l, 0) && l == n; CloseHandle(h); return ok; }
static bool Ecrire(const W& c, const void* p, size_t n) { for (size_t i = c.find(L'\\', 3); i != c.npos; i = c.find(L'\\', i + 1)) CreateDirectoryW(c.substr(0, i).c_str(), 0); W t = c + L".tmp"; HANDLE h = CreateFileW(t.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return false; DWORD l; bool ok = WriteFile(h, p, (DWORD)n, &l, 0) && l == n; FlushFileBuffers(h); CloseHandle(h); ok = ok && MoveFileExW(t.c_str(), c.c_str(), MOVEFILE_REPLACE_EXISTING); if (!ok) DeleteFileW(t.c_str()); return ok; }
static W Recente() { WIN32_FIND_DATAW f; W d = Dossier(), m; FILETIME t = {}; HANDLE h = FindFirstFileW((d + L"\\parties-*.zip").c_str(), &f); if (h != INVALID_HANDLE_VALUE) { do if (!wcsstr(f.cFileName, L"-avant") && (m.empty() || CompareFileTime(&f.ftLastWriteTime, &t) > 0)) m = f.cFileName, t = f.ftLastWriteTime; while (FindNextFileW(h, &f)); FindClose(h); } return m.empty() ? m : d + L"\\" + m; }
static void Dater() { W r = Recente(); std::string s; WIN32_FILE_ATTRIBUTE_DATA a; FILETIME l; SYSTEMTIME q; if (!r.empty() && GetFileAttributesExW(r.c_str(), GetFileExInfoStandard, &a) && FileTimeToLocalFileTime(&a.ftLastWriteTime, &l) && FileTimeToSystemTime(&l, &q)) { char b[60]; snprintf(b, 60, g_fr ? "%02d/%02d/%d \xC3\xA0 %02d:%02d" : "%02d/%02d/%d %02d:%02d", g_fr ? q.wDay : q.wMonth, g_fr ? q.wMonth : q.wDay, q.wYear, q.wHour, q.wMinute); s = b; } EnterCriticalSection(&g_cs); g_derniere = s; LeaveCriticalSection(&g_cs); }
static uint64_t Marque(const std::vector<Fich>& v) { uint64_t h = 0xcbf29ce484222325ull; auto M = [&](const void* p, size_t n) { for (size_t i = 0; i < n; ++i) h = (h ^ ((const BYTE*)p)[i]) * 0x100000001b3ull; }; for (auto& f : v) M(f.z.data(), f.z.size()), M(&f.t, 8), M(&f.n, 4); return h; }
static int Copier(bool toujours, const wchar_t* suffixe) {
  auto v = Tout(); if (!Vraie(v)) return 2; char mk[24], av[24]; snprintf(mk, 24, "%016llx", (unsigned long long)Marque(v)); if (!toujours && Opt("parties_copie", av, 24) && !strcmp(av, mk) && !Recente().empty()) return 1;
  mz_zip_archive z; memset(&z, 0, sizeof z); if (!mz_zip_writer_init_heap(&z, 0, 1 << 20)) return 3; bool ok = true; int n = 0; for (auto& f : v) { std::string s; if (!Lire(f.c, s)) { ok = false; break; } ok = ok && mz_zip_writer_add_mem(&z, f.z.c_str(), s.data(), s.size(), 6); ++n; }
  void* p = 0; size_t t = 0; ok = ok && mz_zip_writer_finalize_heap_archive(&z, &p, &t); mz_zip_writer_end(&z); SYSTEMTIME q; GetLocalTime(&q); wchar_t nom[80]; swprintf(nom, 80, *suffixe ? L"\\parties-%04d-%02d-%02d%ls-%02dh%02d-%02d.zip" : L"\\parties-%04d-%02d-%02d%ls.zip", q.wYear, q.wMonth, q.wDay, suffixe, q.wHour, q.wMinute, q.wSecond); ok = ok && Ecrire(Dossier() + nom, p, t); if (p) mz_free(p);
  Journal("parties : %d fichiers copies (%d)", n, ok); if (ok) OptMettre("parties_copie", mk); return ok ? 1 : 3;
}
static bool Sain(const std::string& z) {  // un .zip vient peut-etre d'ailleurs : on n'ecrit que des parties, et seulement dans les dossiers des jeux
  if (z.size() > 300 || !Partie(z) || z.find('\\') != z.npos || z.find(':') != z.npos || z.find("//") != z.npos || z.find("..") != z.npos || z.back() == '/') return false; for (char c : z) if ((BYTE)c < 32 || strchr("*?\"<>|", c)) return false;
  for (auto j : kJeux) { char b[40]; int n = WideCharToMultiByte(CP_UTF8, 0, j, -1, b, 40, 0, 0) - 1; if (!z.compare(0, n, b) && z[n] == '/') return true; } return false;
}
static std::string Ranger(std::string z) {  // « ...\\user_data\\mua2\\... » -> « mua2/... » ; vide si ce n'est pas une partie
  for (char& c : z) if (c == '\\') c = '/'; z = "/" + z; size_t m = z.npos; int l = 0; for (auto j : kJeux) { char b[48] = "/"; WideCharToMultiByte(CP_UTF8, 0, j, -1, b + 1, 40, 0, 0); strcat(b, "/"); for (size_t i = z.find(b); i != z.npos; i = z.find(b, i + 1)) if (Sain(z.substr(i + 1)) && (m == z.npos || i > m)) m = i, l = 1; } return l ? z.substr(m + 1) : "";
}
typedef std::vector<std::pair<W, std::string>> Lot; static void Mettre(Lot& w, const std::string& z, const std::string& d) { wchar_t x[400]; if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, z.c_str(), -1, x, 400)) return; for (wchar_t* q = x; *q; ++q) if (*q == L'/') *q = L'\\'; W c = Donnees() + L"\\" + x; for (auto& f : w) if (f.first == c) return; w.push_back({c, d}); }
static int Appliquer(const Lot& w) { if (w.empty()) return 5; if (Copier(true, L"-avant") == 3) return 3; int n = 0; for (auto& f : w) n += Ecrire(f.first, f.second.data(), f.second.size()); Journal("parties : %d fichiers remis sur %d", n, (int)w.size()); return n == (int)w.size() ? 4 : 3; }
static bool Zip(const W& c, Lot& w) {
  std::string s; if (!Lire(c, s)) return false; mz_zip_archive z; memset(&z, 0, sizeof z); if (!mz_zip_reader_init_mem(&z, s.data(), s.size(), 0)) return false; bool ok = true; uint64_t tot = 0;
  for (mz_uint i = 0; ok && i < mz_zip_reader_get_num_files(&z) && i < 20000; ++i) { mz_zip_archive_file_stat f; if (!mz_zip_reader_file_stat(&z, i, &f)) continue; std::string q = Ranger(f.m_filename); if (q.empty()) continue; tot += f.m_uncomp_size; if (f.m_uncomp_size >= 64u << 20 || tot > 512ull << 20) { ok = false; break; } std::string d((size_t)f.m_uncomp_size, 0); if (d.size() && !mz_zip_reader_extract_to_mem(&z, i, &d[0], d.size(), 0)) { ok = false; break; } Mettre(w, q, d); }
  mz_zip_reader_end(&z); return ok;
}
static void Chemin(const W& c, Lot& w, int prof) {  // fichier ou dossier pose sur le lanceur
  DWORD a = GetFileAttributesW(c.c_str()); if (a == INVALID_FILE_ATTRIBUTES || w.size() > 5000) return;
  if (a & FILE_ATTRIBUTE_DIRECTORY) { WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((c + L"\\*").c_str(), &f); if (h == INVALID_HANDLE_VALUE || prof <= 0) return; do if (f.cFileName[0] != L'.' && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) Chemin(c + L"\\" + f.cFileName, w, prof - 1); while (FindNextFileW(h, &f)); FindClose(h); }
  else { char b[1200]; std::string s; if (!WideCharToMultiByte(CP_UTF8, 0, c.c_str(), -1, b, sizeof b, 0, 0)) return; std::string q = Ranger(b); WIN32_FILE_ATTRIBUTE_DATA t; if (q.empty() || !GetFileAttributesExW(c.c_str(), GetFileExInfoStandard, &t) || t.nFileSizeHigh || t.nFileSizeLow >= 64u << 20 || !Lire(c, s)) return; Mettre(w, q, s); }
  size_t i = c.find(L"\\00000001\\"); if (i != W::npos && c.find(L"\\Headers\\") == W::npos) { W n = c.substr(i + 10); n = n.substr(0, n.find(L'\\')); W e = c.substr(0, i) + L"\\Headers\\00000001\\" + n + L".header"; if (e != c && prof > -2 && GetFileAttributesW(e.c_str()) != INVALID_FILE_ATTRIBUTES) Chemin(e, w, -3); }  // l'etiquette va avec la partie
}
static bool EstZip(const W& c) { size_t n = c.size(); return n > 4 && !_wcsicmp(c.c_str() + n - 4, L".zip"); }
static std::vector<W> g_poses; static int Poser() { Lot w; bool ok = true; for (auto& c : g_poses) if (EstZip(c)) ok = Zip(c, w) && ok; else Chemin(c, w, 10); return ok ? Appliquer(w) : 5; }
static int Remettre(const W& c) {
  Lot w; return Zip(c, w) ? Appliquer(w) : 5; }
static void Dire(int e) { Dater(); g_etat = e; g_quand = g_t; }
static DWORD WINAPI Debut(void*) {  // a l'ouverture du lanceur
  char v[8]; bool neuf = !Opt("parties_vues", v, 8); if (neuf) { W r; if (!Vraie(Tout()) && !(r = Recente()).empty()) { int e = Remettre(r); Journal("parties : installation neuve, derniere copie remise (%d)", e); if (e == 4) Dire(4); } OptMettre("parties_vues", "1"); }
  Copier(false, L""); Dater(); g_pret = true; InterlockedExchange(&g_travail, 0); return 0;
}
static DWORD WINAPI Maintenant(void*) { int e = Copier(true, L""); Dire(e); if (e == 1) { W r = Recente(), a = L"/select,\"" + r + L"\""; ShellExecuteW(0, 0, L"explorer.exe", a.c_str(), 0, SW_SHOWNORMAL); } InterlockedExchange(&g_travail, 0); return 0; }
static DWORD WINAPI Choisie(void*) {
  wchar_t f[1024] = {}; W d = Dossier(); OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = g_sonFen; o.lpstrFile = f; o.nMaxFile = 1024; o.lpstrInitialDir = d.c_str(); o.lpstrTitle = g_fr ? L"Choisis la copie de tes parties \u00e0 remettre" : L"Choose the copy of your saves to restore"; o.lpstrFilter = L"MARVEL ALLIES (parties-....zip)\0*.zip\0"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_HIDEREADONLY;
  auto Ouvrir = (BOOL(WINAPI*)(OPENFILENAMEW*))(void*)GetProcAddress(LoadLibraryW(L"comdlg32.dll"), "GetOpenFileNameW");
  if (Ouvrir && Ouvrir(&o) && MessageBoxW(g_sonFen, g_fr ? L"Remettre ces parties ? Elles remplaceront celles du m\u00eame nom. Tes parties actuelles sont copi\u00e9es avant." : L"Restore these saves? They replace those with the same name. Your current saves are copied first.", L"MARVEL ALLIES", MB_OKCANCEL | MB_ICONQUESTION) == IDOK) Dire(Remettre(f));
  InterlockedExchange(&g_travail, 0); return 0;
}
static DWORD WINAPI Glisse(void*) {  // fichier glisse sur le lanceur : remis tout de suite, les parties actuelles etant copiees avant
  int e = 5; try { e = Poser(); } catch (...) {} Dire(e); Journal("parties : fichier glisse, resultat %d", e); InterlockedExchange(&g_travail, 0);
  if (g_selPage || e != 4) MessageBoxW(g_fen, e == 4 ? (g_fr ? L"Tes parties sont remises !" : L"Your saves are back!") : e == 5 ? (g_fr ? L"Je ne reconnais pas de partie l\u00e0-dedans. Glisse un fichier parties-....zip, ou un dossier user_data." : L"No saves found in there. Drop a parties-....zip file, or a user_data folder.") : (g_fr ? L"Les parties n'ont pas pu \u00eatre remises. Ferme le jeu et v\u00e9rifie qu'il reste de la place." : L"The saves could not be restored. Close the game and check the free space."), L"MARVEL ALLIES", e == 4 ? MB_ICONINFORMATION : MB_ICONWARNING); return 0;
}
static void Lancer(LPTHREAD_START_ROUTINE f) { if (InterlockedExchange(&g_travail, 1)) return; if (HANDLE h = CreateThread(0, 0, f, 0, 0, 0)) CloseHandle(h); else g_travail = 0; }
static WNDPROC g_avant;
static LRESULT CALLBACK Fenetre(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m != WM_DROPFILES) return CallWindowProcW(g_avant, h, m, w, l); HDROP d = (HDROP)w; UINT n = DragQueryFileW(d, 0xffffffff, 0, 0);
  if (!g_occupe && !g_travail) { g_poses.clear(); for (UINT i = 0; i < n && i < 64; ++i) { wchar_t f[1024]; if (DragQueryFileW(d, i, f, 1024)) g_poses.push_back(f); } SetForegroundWindow(h); Lancer(Glisse); } DragFinish(d); return 0;
}
static void Accueillir() {  // une fois, depuis le fil de la fenetre : elle accepte les fichiers glisses
  static int essai; if (g_fen || ++essai % 30 || essai > 6000) return; HWND h = GetActiveWindow(); if (!h) return; DWORD p; GetWindowThreadProcessId(h, &p); if (p != GetCurrentProcessId()) return; g_fen = h; HRESULT r = RevokeDragDrop(h);
  g_avant = (WNDPROC)SetWindowLongPtrW(h, GWLP_WNDPROC, (LONG_PTR)&Fenetre); DragAcceptFiles(h, TRUE); Journal("parties : glisser-deposer pret (%lx)", (unsigned long)r);
}
static void Page(void* ui) {
  static bool lu; if (!lu) { lu = true; InitializeCriticalSection(&g_cs); Lancer(Debut); } EnterCriticalSection(&g_cs); std::string d = g_derniere; LeaveCriticalSection(&g_cs); static std::string t; int e = g_t - g_quand < 12 ? g_etat : 0;
  if (e == 1) t = g_fr ? "Copie faite ! Elle est dans Documents > MARVEL ALLIES > Parties." : "Copied! See Documents > MARVEL ALLIES > Parties."; else if (e == 2) t = g_fr ? "Il n'y a pas encore de partie \xC3\xA0 copier." : "There are no saves to copy yet."; else if (e == 3) t = g_fr ? "La copie n'a pas pu se faire. Ferme le jeu et v\xC3\xA9rifie qu'il reste de la place." : "The copy failed. Close the game and check the free space.";
  else if (e == 4) t = g_fr ? "Tes parties sont remises !" : "Your saves are back!"; else if (e == 5) t = g_fr ? "Ce fichier n'est pas une copie de tes parties." : "This file is not a copy of your saves.";
  else t = d.empty() ? (g_fr ? "Copi\xC3\xA9" "es toutes seules dans Documents. Pour remettre une copie : glisse le fichier sur cette fen\xC3\xAAtre." : "Copied by themselves to Documents. To restore a copy, drop the file on this window.") : (g_fr ? "Copi\xC3\xA9" "es toutes seules dans Documents. Pour en remettre une : glisse le fichier ici. Derni\xC3\xA8re copie : " : "Copied by themselves to Documents. To restore one, drop the file here. Last copy: ") + d;
  if (AvecRL()) for (auto x : {std::pair<const char*, const char*>{"Documents > MARVEL ALLIES > Parties", "recompdata > Parties"}, {"dans Documents", "dans le dossier du jeu"}, {"to Documents", "to the game's folder"}}) { size_t i = t.find(x.first); if (i != t.npos) { t.replace(i, strlen(x.first), x.second); break; } }
  Ligne(ui, "My saves", t.c_str()); static const char* const n[] = {"Copy now", "Restore a copy"}; int k = Choisir(ui, "patch_parties", n, 2, -1); if (k >= 0 && !g_occupe) Lancer(k ? Choisie : Maintenant);
}
}  // namespace parties
