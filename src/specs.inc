// ---------------------------------------------------------------- page « Mes specs » : les composants du PC, lus sur place (rien n'est envoye)
#include <winioctl.h>
namespace specs {
struct Carte { char nom[24], gros[160], l1[160], l2[160]; float jauge; char val[48]; };  // jauge < 0 : aucune
static Carte g_c[8]; static volatile bool g_pret; static volatile DWORD g_vue; static CRITICAL_SECTION g_cs; static bool g_rtx, g_x2;
static void Utf(char* o, size_t n, const wchar_t* w) { if (!WideCharToMultiByte(CP_UTF8, 0, w, -1, o, (int)n - 1, 0, 0)) *o = 0; o[n - 1] = 0; }
static void Net(char* s) {  // espaces en double, marques deposees
  std::string r(s); for (S x : {"(R)", "(r)", "(TM)", "(tm)", "\xC2\xAE", "\xE2\x84\xA2", " CPU", " Processor"}) for (size_t p; (p = r.find(x)) != r.npos;) r.erase(p, strlen(x));
  std::string q; for (char c : r) if (c != ' ' || (!q.empty() && q.back() != ' ')) q += c; while (!q.empty() && q.back() == ' ') q.pop_back(); strcpy(s, q.c_str());
}
static bool Reg(const wchar_t* k, const wchar_t* v, char* o, size_t n) { wchar_t b[256] = {}; DWORD t = sizeof b - 2; *o = 0; if (RegGetValueW(HKEY_LOCAL_MACHINE, k, v, RRF_RT_REG_SZ, 0, b, &t)) return false; Utf(o, n, b); return *o != 0; }
static DWORD RegN(const wchar_t* k, const wchar_t* v) { DWORD x = 0, t = 4; return RegGetValueW(HKEY_LOCAL_MACHINE, k, v, RRF_RT_REG_DWORD, 0, &x, &t) ? 0 : x; }
static void Memoires(char* o, size_t n) {  // barrettes, d'apres le BIOS
  *o = 0; DWORD t = GetSystemFirmwareTable('RSMB', 0, 0, 0); if (t < 16 || t > 1 << 20) return; std::vector<BYTE> b(t); if (GetSystemFirmwareTable('RSMB', 0, b.data(), t) != t) return;
  size_t p = 8, fin = t; int nb = 0; unsigned vit = 0, taille = 0; bool pareil = true; int type = 0;
  while (p + 4 <= fin) { BYTE ty = b[p], l = b[p + 1]; if (l < 4 || p + l > fin) break;
    if (ty == 17 && l >= 0x15) { unsigned s = b[p + 0xC] | b[p + 0xD] << 8; if (s == 0x7fff && l >= 0x20) memcpy(&s, &b[p + 0x1C], 4); else if (s & 0x8000) s = 0; if (s && s != 0xffff) { if (nb && s != taille) pareil = false; taille = s; ++nb; type = b[p + 0x12]; unsigned v = l >= 0x22 ? b[p + 0x20] | b[p + 0x21] << 8 : 0; if (!v && l >= 0x17) v = b[p + 0x15] | b[p + 0x16] << 8; if (v > vit && v < 0xffff) vit = v; } }
    p += l; while (p + 1 < fin && (b[p] || b[p + 1])) ++p; p += 2; if (ty == 127) break; }
  S nt = type == 0x18 ? "DDR3" : type == 0x1A ? "DDR4" : type == 0x22 ? "DDR5" : type == 0x1E ? "LPDDR4" : type == 0x23 ? "LPDDR5" : ""; if (!nb) return;
  int k = snprintf(o, n, "%s", nt); if (vit) k += snprintf(o + k, n - k, "%s%u MHz", k ? "  " : "", vit); if (pareil && taille >= 1024) snprintf(o + k, n - k, g_fr ? "%s%d x %u Go" : "%s%d x %u GB", k ? "  \xC2\xB7  " : "", nb, taille / 1024);
}
static void Lire() {
  static Carte c[8]; memset(c, 0, sizeof c); for (auto& x : c) x.jauge = -1; char a[160], b[160]; MEMORYSTATUSEX m; m.dwLength = sizeof m; GlobalMemoryStatusEx(&m); const float G = 1073741824.f; S go = g_fr ? "Go" : "GB";
  // processeur
  strcpy(c[0].nom, "Processor"); if (!Reg(L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString", c[0].gros, 160)) strcpy(c[0].gros, "?"); Net(c[0].gros); if (char* q = strstr(c[0].gros, "-Core")) { while (q > c[0].gros && q[-1] != ' ') --q; if (q > c[0].gros) q[-1] = 0; } if (char* q = strstr(c[0].gros, " @ ")) *q = 0;
  { DWORD t = 0; GetLogicalProcessorInformationEx(RelationProcessorCore, 0, &t); std::vector<BYTE> v(t + 8); int n = 0; if (t && GetLogicalProcessorInformationEx(RelationProcessorCore, (SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*)v.data(), &t)) for (DWORD p = 0; p < t;) { auto* e = (SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*)(v.data() + p); ++n; p += e->Size; if (!e->Size) break; }
    DWORD mhz = RegN(L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"~MHz"); snprintf(c[0].l1, 160, g_fr ? "%d c\xC5\x93urs  \xC2\xB7  %lu threads" : "%d cores  \xC2\xB7  %lu threads", n, GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)); if (mhz) snprintf(c[0].l2, 160, g_fr ? "%.1f GHz de base" : "%.1f GHz base", mhz / 1000.f); if (g_fr) for (char* p = c[0].l2; *p; ++p) if (*p == '.') *p = ','; } c[0].jauge = 0;
  // carte graphique : celle qui a le plus de memoire
  strcpy(c[1].nom, "Graphics card"); strcpy(c[1].gros, "?");
  if (auto f = (HRESULT(WINAPI*)(REFIID, void**))(void*)GetProcAddress(LoadLibraryW(L"dxgi.dll"), "CreateDXGIFactory1")) { static const GUID iF = {0x770aae78, 0xf26f, 0x4dba, {0xa8, 0x29, 0x25, 0x3c, 0x83, 0xd1, 0xb3, 0x87}}, iD = {0x54ec77fa, 0x1377, 0x44e6, {0x8c, 0x32, 0x88, 0xfd, 0x5f, 0x44, 0xc8, 0x4c}}; IDXGIFactory1* fa = 0; SIZE_T mx = 0; bool un = false;
    if (SUCCEEDED(f(iF, (void**)&fa)) && fa) { IDXGIAdapter1* ad; for (UINT i = 0; fa->EnumAdapters1(i, &ad) == S_OK; ++i) { DXGI_ADAPTER_DESC1 d; if (SUCCEEDED(ad->GetDesc1(&d)) && !(d.Flags & 2) && (!un || d.DedicatedVideoMemory > mx)) { un = true; mx = d.DedicatedVideoMemory; Utf(c[1].gros, 160, d.Description); Net(c[1].gros); snprintf(c[1].l1, 160, g_fr ? "%.0f %s de VRAM" : "%.0f %s of VRAM", mx / G, go); LARGE_INTEGER v; c[1].l2[0] = 0;
      if (ad->CheckInterfaceSupport(iD, &v) == S_OK) { unsigned p[4] = {HIWORD(v.HighPart), LOWORD(v.HighPart), HIWORD(v.LowPart), LOWORD(v.LowPart)}; if (d.VendorId == 0x10de) { unsigned n = (p[2] % 10) * 10000 + p[3]; snprintf(c[1].l2, 160, g_fr ? "Pilote NVIDIA %u.%02u" : "NVIDIA driver %u.%02u", n / 100, n % 100); } else snprintf(c[1].l2, 160, g_fr ? "Pilote %u.%u.%u.%u" : "Driver %u.%u.%u.%u", p[0], p[1], p[2], p[3]); } } ad->Release(); } fa->Release(); } }
  g_rtx = strstr(c[1].gros, "RTX") != 0; g_x2 = strstr(c[1].gros, "RTX 40") || strstr(c[1].gros, "RTX 50"); c[1].jauge = 0;
  // memoire vive
  strcpy(c[2].nom, "Memory"); snprintf(c[2].gros, 160, "%.0f %s", m.ullTotalPhys / G + .2f, go); Memoires(c[2].l1, 160); c[2].jauge = 0;
  // disque du jeu
  strcpy(c[3].nom, "Game drive"); { wchar_t p[MAX_PATH], v[8]; GetModuleFileNameW(0, p, MAX_PATH); swprintf(v, 8, L"%lc:\\", p[0]); ULARGE_INTEGER l, t; if (p[1] == L':' && GetDiskFreeSpaceExW(v, &l, &t, 0)) { snprintf(c[3].l1, 160, g_fr ? "%.0f Go libres sur %.0f" : "%.0f GB free of %.0f", l.QuadPart / G, t.QuadPart / G); c[3].jauge = 1 - (float)((double)l.QuadPart / t.QuadPart); snprintf(c[3].val, 48, "%.0f %%", c[3].jauge * 100); }
    snprintf(c[3].gros, 160, g_fr ? "Disque %lc:" : "Drive %lc:", p[0]); swprintf(v, 8, L"\\\\.\\%lc:", p[0]); HANDLE h = CreateFileW(v, 0, 3, 0, OPEN_EXISTING, 0, 0);
    if (h != INVALID_HANDLE_VALUE) { STORAGE_PROPERTY_QUERY q = {}; BYTE r[1024] = {}; DWORD n; bool ssd = false; S bus = ""; q.PropertyId = (STORAGE_PROPERTY_ID)7; if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof q, r, sizeof r, &n, 0) && n >= 9) ssd = !r[8]; memset(r, 0, sizeof r); q.PropertyId = StorageDeviceProperty;
      if (DeviceIoControl(h, IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof q, r, sizeof r - 1, &n, 0)) { auto* e = (STORAGE_DEVICE_DESCRIPTOR*)r; if (e->ProductIdOffset && e->ProductIdOffset < 1000) { snprintf(a, 160, "%s", (char*)r + e->ProductIdOffset); Net(a); if (*a) strcpy(c[3].gros, a); } bus = (int)e->BusType == 17 ? "NVMe" : (int)e->BusType == 11 ? "SATA" : (int)e->BusType == 7 ? "USB" : ""; } snprintf(c[3].l2, 160, "%s%s%s", ssd ? "SSD" : g_fr ? "Disque dur" : "Hard drive", *bus ? " " : "", bus); CloseHandle(h); } }
  // ecran
  strcpy(c[4].nom, "Screen"); { MONITORINFOEXW i; i.cbSize = sizeof i; DEVMODEW d = {}; d.dmSize = sizeof d; HWND w = GetForegroundWindow(); if (GetMonitorInfoW(MonitorFromWindow(w, MONITOR_DEFAULTTOPRIMARY), &i) && EnumDisplaySettingsW(i.szDevice, ENUM_CURRENT_SETTINGS, &d)) { snprintf(c[4].gros, 160, "%lu x %lu", d.dmPelsWidth, d.dmPelsHeight); float r = d.dmPelsHeight ? (float)d.dmPelsWidth / d.dmPelsHeight : 0; S fo = r > 3.2f ? "32:9" : r > 2.2f ? "21:9 ultrawide" : r > 1.7f ? "16:9" : r > 1.5f ? "16:10" : r > 1 ? "4:3" : ""; if (d.dmDisplayFrequency > 1) snprintf(c[4].l1, 160, "%lu Hz  \xC2\xB7  %s", d.dmDisplayFrequency, fo); else strcpy(c[4].l1, fo);
      UINT32 np = 0, nm = 0; if (!GetDisplayConfigBufferSizes(2, &np, &nm) && np && np < 64 && nm < 256) { std::vector<DISPLAYCONFIG_PATH_INFO> P(np); std::vector<DISPLAYCONFIG_MODE_INFO> M(nm); if (!QueryDisplayConfig(2, &np, P.data(), &nm, M.data(), 0)) for (UINT32 k = 0; k < np; ++k) { DISPLAYCONFIG_SOURCE_DEVICE_NAME s = {}; s.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof s, P[k].sourceInfo.adapterId, P[k].sourceInfo.id}; DISPLAYCONFIG_TARGET_DEVICE_NAME t = {}; t.header = {DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, sizeof t, P[k].targetInfo.adapterId, P[k].targetInfo.id}; if (!DisplayConfigGetDeviceInfo(&s.header) && !wcscmp(s.viewGdiDeviceName, i.szDevice) && !DisplayConfigGetDeviceInfo(&t.header)) Utf(c[4].l2, 160, t.monitorFriendlyDeviceName); } } } }
  if (!c[4].gros[0]) strcpy(c[4].gros, "?");
  // carte mere
  strcpy(c[5].nom, "Motherboard"); static const wchar_t B[] = L"HARDWARE\\DESCRIPTION\\System\\BIOS"; if (!Reg(B, L"BaseBoardProduct", c[5].gros, 160)) strcpy(c[5].gros, "?"); Net(c[5].gros); if (Reg(B, L"BaseBoardManufacturer", a, 160)) { Net(a); strcpy(c[5].l1, a); } if (Reg(B, L"BIOSVersion", b, 80)) snprintf(c[5].l2, 160, "BIOS %s", b);
  // Windows
  strcpy(c[6].nom, "Windows"); { static const wchar_t W[] = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion"; char bu[32] = "", ve[32] = "", ed[64] = ""; Reg(W, L"CurrentBuildNumber", bu, 32); if (!Reg(W, L"DisplayVersion", ve, 32)) Reg(W, L"ReleaseId", ve, 32); Reg(W, L"EditionID", ed, 64); S e = !strncmp(ed, "Core", 4) ? (g_fr ? "Famille" : "Home") : !strncmp(ed, "Professional", 12) ? (g_fr ? "Professionnel" : "Pro") : ""; snprintf(c[6].gros, 160, "Windows %s%s%s", atoi(bu) >= 22000 ? "11" : "10", *e ? " " : "", e); snprintf(c[6].l1, 160, "Version %s", *ve ? ve : "?"); snprintf(c[6].l2, 160, "Build %s", bu); }
  strcpy(c[7].nom, "Compatibility"); snprintf(c[7].gros, 160, "%s", g_rtx ? "NVIDIA DLSS + AMD FSR" : "AMD FSR 3.1"); strcpy(c[7].l1, g_rtx ? (g_fr ? "DLSS : oui, le meilleur choix pour ta carte" : "DLSS: yes, the best choice for your card") : g_fr ? "DLSS : non (il faut une GeForce RTX)" : "DLSS: no (needs a GeForce RTX)"); strcpy(c[7].l2, g_x2 ? (g_fr ? "G\xC3\xA9n\xC3\xA9ration d'images x2 : oui" : "Frame generation x2: yes") : g_fr ? "G\xC3\xA9n\xC3\xA9ration d'images x2 : non (RTX 40 ou 50)" : "Frame generation x2: no (RTX 40 or 50)");
  EnterCriticalSection(&g_cs); memcpy(g_c, c, sizeof c); LeaveCriticalSection(&g_cs);
}
static DWORD WINAPI Fil(void*) {
  Lire(); g_pret = true; Journal("specs : %s | %s | %s %s | %s %s | %s %s | %s | %s", g_c[0].gros, g_c[1].gros, g_c[2].gros, g_c[2].l1, g_c[3].gros, g_c[3].l2, g_c[4].gros, g_c[4].l1, g_c[5].gros, g_c[6].gros); bool fr = g_fr; LirePc();
  for (;;) { Sleep(700); if (GetTickCount() - g_vue > 1500) continue; if (fr != g_fr) { fr = g_fr; Lire(); } nv::Charge(&g_im.gpu); LirePc(); EnterCriticalSection(&g_cs); g_c[0].jauge = g_pc.cpu / 100; snprintf(g_c[0].val, 48, "%.0f %%", g_pc.cpu);
    g_c[1].jauge = g_im.gpu > 0 ? g_im.gpu / 100 : -1; if (g_pc.vramT > 0) snprintf(g_c[1].val, 48, g_fr ? "%.0f %%   VRAM %.1f Go" : "%.0f %%   VRAM %.1f GB", g_im.gpu, g_pc.vram); else snprintf(g_c[1].val, 48, "%.0f %%", g_im.gpu); g_c[2].jauge = g_pc.ramT > 0 ? g_pc.ram / g_pc.ramT : -1; snprintf(g_c[2].val, 48, g_fr ? "%.1f Go pris" : "%.1f GB used", g_pc.ram); if (g_fr) for (int i : {1, 2}) for (char* p = g_c[i].val; *p; ++p) if (*p == '.') *p = ','; LeaveCriticalSection(&g_cs); }
}
static void Copier() {
  std::string t = "MARVEL ALLIES " EDITION "\r\n"; EnterCriticalSection(&g_cs); for (auto& c : g_c) { t += std::string(Tr(c.nom)) + " : " + c.gros; if (c.l1[0]) t += std::string(", ") + c.l1; if (c.l2[0]) t += std::string(", ") + c.l2; t += "\r\n"; } LeaveCriticalSection(&g_cs);
  int n = MultiByteToWideChar(CP_UTF8, 0, t.c_str(), -1, 0, 0); HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n * 2); if (!h) return; MultiByteToWideChar(CP_UTF8, 0, t.c_str(), -1, (wchar_t*)GlobalLock(h), n); GlobalUnlock(h); if (OpenClipboard(0)) { EmptyClipboard(); if (SetClipboardData(CF_UNICODETEXT, h)) h = 0; CloseClipboard(); } if (h) GlobalFree(h);
}
static void Lancer();
static void Page(void*) {
  Lancer();
  if (!g_pret) { oTextU(Tr("Reading your PC..."), 0); return; } static Carte c[8]; EnterCriticalSection(&g_cs); memcpy(c, g_c, sizeof c); LeaveCriticalSection(&g_cs);
  ImVec2 o, t; fCurseur(&o); fFenTaille(&t); float s = g_e, L = t.x - 26 * s; int col = L / s > 1350 ? 3 : L / s > 700 ? 2 : 1; float esp = 20 * s, w = (L - esp * (col - 1)) / col, h = 138 * s; DL* d = fListe(); static float ja[8];
  for (int i = 0; i < 8; ++i) {
    ImVec2 a(o.x + 4 * s + (i % col) * (w + esp), o.y + 14 * s + (i / col) * (h + 26 * s)), b(a.x + w, a.y + h); fPlacer(a); char id[24]; sprintf(id, "##specs%d", i); oInvis(id, {w, h}, ImGuiButtonFlags_EnableNav); bool su = fSurvol(0); Anim& n = Animer(fId(), su, false, false); Noter(); if (FocusNav()) Cadre(d, a, b, 14 * s);
    float le = n.s * 3 * s; a.x -= le * .5f; a.y -= le; b.x -= le * .5f; b.y -= le; Pave(d, a, b, 14 * s, Mel(kBouton, kBoutonS, .25f + .5f * n.s), Mel({.42f, .38f, .50f, 1}, kIvoire, n.s), 2.2f * s, (5 + 3 * n.s) * s, 1, 0);
    fClip(d, a, b, true); Trame(d, {b.x - 150 * s, b.y - 90 * s}, {b.x - 12 * s, b.y}, g_acc, .28f, 11 * s, 4.2f * s, true); fDeclip(d);
    S nom = Tr(c[i].nom); float tn = 17 * s; ImVec2 m = Mesure(g_gras, tn, nom); Pave(d, {a.x + 14 * s, a.y - 11 * s}, {a.x + 14 * s + m.x + 30 * s, a.y + 15 * s}, 6 * s, kJaune, kNoir, 2 * s, 3 * s, 1, 0); Ecrit(d, g_gras, tn, {a.x + 29 * s, a.y + 2 * s - m.y * .5f + s}, C(kNoir), nom);
    ImFont* fo = g_titre ? g_titre : g_gras; float tg = 27 * s, pl = w - 52 * s; m = Mesure(fo, tg, c[i].gros); if (m.x > pl) { tg *= pl / m.x; m = Mesure(fo, tg, c[i].gros); } float x = a.x + 26 * s, cy = a.y + 38 * s; Ecrit(d, fo, tg, {x + 2 * s, cy - m.y * .5f + 2 * s}, C(kNoir), c[i].gros); Ecrit(d, fo, tg, {x, cy - m.y * .5f}, C(kIvoire), c[i].gros);
    float tl = 16 * s; ImU32 gc = C({.82f, .80f, .88f, 1}); Ecrit(d, g_corps, tl, {x - 2 * s, a.y + 58 * s}, gc, c[i].l1); Ecrit(d, g_corps, tl, {x - 4 * s, a.y + 79 * s}, C({.64f, .61f, .72f, 1}), c[i].l2);
    if (c[i].jauge >= 0) { float v = c[i].jauge > 1 ? 1 : c[i].jauge; ja[i] = Vers(ja[i], v, 6); m = Mesure(g_corps, tl, c[i].val); float y = a.y + 116 * s, x0 = x - 6 * s, x1 = b.x - 36 * s - m.x; Ecrit(d, g_corps, tl, {b.x - 24 * s - m.x, y - m.y * .5f}, C(kIvoire), c[i].val); ImVec4 k = v < .75f ? ImVec4(.36f, .88f, .42f, 1) : v < .92f ? ImVec4(1, .78f, .16f, 1) : ImVec4(1, .27f, .24f, 1); Pave(d, {x0, y - 5 * s}, {x1, y + 5 * s}, 4 * s, {.05f, .04f, .075f, 1}, {.42f, .38f, .50f, 1}, 1.3f * s, 0, 1, 0); float lx = (x1 - x0 - 6 * s) * ja[i]; if (lx > 8 * s) Pave(d, {x0 + 3 * s, y - 3 * s}, {x0 + 3 * s + lx, y + 3 * s}, 3 * s, k, k, 0, 0, 1, 0); }
  }
  float y = o.y + 14 * s + ((8 + col - 1) / col) * (h + 26 * s) + 4 * s; fPlacer({o.x, y});
  static double cop = -9; Ligne(g_ui, "Copy my specs", "Handy to ask for help: paste them in a message. Nothing is sent by the launcher."); static const ImVec2 la(-FLT_MIN, 0); if (hButton(fTemps() - cop < 2 ? "Copied!" : "Copy", la)) { Copier(); cop = fTemps(); }
}
// pour la page MUA 3, qui dessine elle-meme ses cartes
static void Lancer() { g_vue = GetTickCount(); static bool fil; if (!fil) { fil = true; InitializeCriticalSection(&g_cs); if (HANDLE t = CreateThread(0, 0, Fil, 0, 0, 0)) CloseHandle(t); } }
static bool Lire3(int i, S* nom, S* gros, S* l1, S* l2, float* j, S* val) { if (!g_pret) return false; static Carte c[8]; if (!i) { EnterCriticalSection(&g_cs); memcpy(c, g_c, sizeof c); LeaveCriticalSection(&g_cs); } static std::string n[8]; n[i] = Tr(c[i].nom); *nom = n[i].c_str(); *gros = c[i].gros; *l1 = c[i].l1; *l2 = c[i].l2; *j = c[i].jauge; *val = c[i].val; return true; }
}  // namespace specs
namespace mua3 { static void SpecsLancer() { specs::Lancer(); } static bool SpecsLire(int i, S* a, S* b, S* c, S* d, float* j, S* v) { return specs::Lire3(i, a, b, c, d, j, v); } static void SpecsCopier() { specs::Copier(); } }
// Appel « dessiner la page » du lanceur : la notre quand « Mes specs » est choisie.
struct Fonc { void** vt; };
static void DessinPage(Fonc* f, void* ui) { if (ui) g_regl = *(void**)(*(BYTE**)ui + 0x1e0); static bool av; if (av != g_specs) { av = g_specs; fMettreDefil(0); } if (g_specs) { g_ui = ui; specs::Page(ui); } else { ((void (*)(Fonc*, void*))f->vt[2])(f, ui); if (ui && g_selPage == 0 && g_jeu == 2) dlc::Page(ui); if (ui && g_selPage == 0) parties::Page(ui); } }
