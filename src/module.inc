// Module Spider-Man : cherche spiderman.module (nom et extension libres) la ou un navigateur le range ; seul le fichier exact, verifie par son empreinte, est accepte.
#include <bcrypt.h>
namespace module {
#include "module_sha.h"
static bool Exact(const wchar_t* p) {
  HANDLE f = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (f == INVALID_HANDLE_VALUE) return false; bool ok = false; BCRYPT_ALG_HANDLE a = 0; BCRYPT_HASH_HANDLE h = 0; DWORD n;
  if (GetFileSize(f, 0) == kTaille && !BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, 0, 0) && !BCryptCreateHash(a, &h, 0, 0, 0, 0, 0)) { BYTE* b = new BYTE[1 << 20]; BYTE o[32] = {}; while (ReadFile(f, b, 1 << 20, &n, 0) && n) BCryptHashData(h, b, n, 0); ok = !BCryptFinishHash(h, o, 32, 0) && !memcmp(o, kSha, 32); delete[] b; }
  if (h) BCryptDestroyHash(h); if (a) BCryptCloseAlgorithmProvider(a, 0); CloseHandle(f); return ok;
}
static bool Prendre(const wchar_t* de, const wchar_t* vers) {  // on verifie la copie, pas l'original
  wchar_t t[MAX_PATH * 2]; swprintf(t, MAX_PATH * 2, L"%ls.tmp", vers); if (!CopyFileW(de, t, FALSE)) return false; SetFileAttributesW(t, FILE_ATTRIBUTE_NORMAL); if (Exact(t) && MoveFileExW(t, vers, MOVEFILE_REPLACE_EXISTING)) return true; DeleteFileW(t); return false;
}
static bool Dans(const wchar_t* dossier, const wchar_t* vers) {
  wchar_t m[MAX_PATH * 2]; swprintf(m, MAX_PATH * 2, L"%ls\\*spiderman*", dossier); WIN32_FIND_DATAW d; HANDLE h = FindFirstFileW(m, &d); if (h == INVALID_HANDLE_VALUE) return false; bool ok = false;
  do { if (d.nFileSizeHigh || d.nFileSizeLow != kTaille) continue; swprintf(m, MAX_PATH * 2, L"%ls\\%ls", dossier, d.cFileName); ok = Prendre(m, vers); } while (!ok && FindNextFileW(h, &d)); FindClose(h); return ok;
}
static bool Trouver(const wchar_t* dossier, const wchar_t* vers) {  // dossier donne, puis Telechargements, Bureau et Documents
  if (dossier && Dans(dossier, vers)) return true;
  for (auto k : {L"{374DE290-123F-4565-9164-39C4925E467B}", L"Desktop", L"Personal"}) { wchar_t p[1024]; DWORD t = sizeof p; if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\User Shell Folders", k, RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ, 0, p, &t)) { if (*k != L'{') continue; ExpandEnvironmentStringsW(L"%USERPROFILE%\\Downloads", p, 1024); } if (Dans(p, vers)) return true; }
  return false;
}
}
