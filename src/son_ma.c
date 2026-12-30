#define STB_VORBIS_HEADER_ONLY
#include "tiers/stb_vorbis.c"
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_ENGINE
#define MA_NO_NODE_GRAPH
#define MA_NO_RESOURCE_MANAGER
#define MINIAUDIO_IMPLEMENTATION
#include "tiers/miniaudio.h"
#undef STB_VORBIS_HEADER_ONLY
#include "tiers/stb_vorbis.c"
#include <math.h>
// Lecteur : tout le morceau en memoire (16 bits, 48 kHz), silences du debut et de la fin coupes, volume lisse, boucle sans trou.
typedef struct { short* p; long long n; float norme; int fondu; } Morceau;
static Morceau g_m; static long long g_pos; static float g_g; static volatile float g_but; static ma_device g_dev; static int g_ouvert; static ma_mutex g_mx; static int g_mxOk;
// Petits bruitages : voix courtes melangees par-dessus la musique, meme si elle est coupee.
typedef struct { const float* p; int n; double pos; float pas, g, d; } Voix; static Voix g_v[10]; static int g_vi;
void Son_Effet(const float* p, int n, float vol, float pan, float pas) {
  if (!g_mxOk || !g_ouvert || !p || n < 2) return; ma_mutex_lock(&g_mx); Voix* v = &g_v[g_vi]; g_vi = (g_vi + 1) % 10; v->p = p; v->n = n; v->pos = 0; v->pas = pas; v->g = vol * (pan > 0 ? 1 - pan * .6f : 1); v->d = vol * (pan < 0 ? 1 + pan * .6f : 1); ma_mutex_unlock(&g_mx);
}
static void effets(float* s) {
  float l = 0, r = 0; for (int k = 0; k < 10; ++k) { Voix* v = &g_v[k]; if (!v->p) continue; int i = (int)v->pos; if (i + 1 >= v->n) { v->p = 0; continue; } float u = (float)(v->pos - i), x = v->p[i] * (1 - u) + v->p[i + 1] * u; l += x * v->g; r += x * v->d; v->pos += v->pas; }
  if (l || r) { s[0] = tanhf(s[0] + l); s[1] = tanhf(s[1] + r); }
}
static void rendre(ma_device* d, void* o, const void* i, ma_uint32 n) {
  float* s = (float*)o; ma_mutex_lock(&g_mx); Morceau m = g_m; float k = 1.f / (48000 * .30f);
  for (ma_uint32 f = 0; f < n; ++f, s += 2) {
    float b = g_but; if (g_g < b) { g_g += k; if (g_g > b) g_g = b; } else if (g_g > b) { g_g -= k; if (g_g < b) g_g = b; }
    if (!m.p || (g_g <= 0 && b <= 0)) { s[0] = s[1] = 0; effets(s); continue; }
    float l = m.p[g_pos * 2] / 32768.f, r = m.p[g_pos * 2 + 1] / 32768.f; long long q = g_pos - (m.n - m.fondu);
    if (m.fondu && q >= 0) { float u = (float)q / m.fondu; l = l * (1 - u) + u * m.p[q * 2] / 32768.f; r = r * (1 - u) + u * m.p[q * 2 + 1] / 32768.f; }
    s[0] = l * g_g * m.norme; s[1] = r * g_g * m.norme; if (++g_pos >= m.n) g_pos = m.fondu; effets(s);
  }
  ma_mutex_unlock(&g_mx); (void)d; (void)i;
}
void Son_Volume(float v) { g_but = v; }
float Son_Niveau(void) { return g_g; }
long long Son_Position(long long* n) { *n = g_m.n; return g_pos; }
int Son_Ouvrir(void) {
  if (!g_mxOk) { ma_mutex_init(&g_mx); g_mxOk = 1; }
  if (!g_ouvert) { ma_device_config k = ma_device_config_init(ma_device_type_playback); k.playback.format = ma_format_f32; k.playback.channels = 2; k.sampleRate = 48000; k.dataCallback = rendre; if (ma_device_init(NULL, &k, &g_dev) != MA_SUCCESS) return 2; if (ma_device_start(&g_dev) != MA_SUCCESS) { ma_device_uninit(&g_dev); return 2; } g_ouvert = 1; }
  return 0;
}
// 0 = ok ; 1 fichier illisible ; 2 pas de sortie audio
int Son_Charger(const wchar_t* f, int boucleExacte) {
  if (!g_mxOk) { ma_mutex_init(&g_mx); g_mxOk = 1; }
  ma_decoder_config c = ma_decoder_config_init(ma_format_s16, 2, 48000); ma_decoder d; if (ma_decoder_init_file_w(f, &c, &d) != MA_SUCCESS) return 1;
  long long cap = 48000LL * 60, n = 0, max = 48000LL * 60 * 15; short* p = (short*)malloc(cap * 4);
  while (p && n < max) { if (n + 48000 > cap) { cap *= 2; short* q = (short*)realloc(p, cap * 4); if (!q) break; p = q; } ma_uint64 lu = 0; ma_result r = ma_decoder_read_pcm_frames(&d, p + n * 2, 48000, &lu); n += lu; if (!lu || r != MA_SUCCESS) break; }
  ma_decoder_uninit(&d); if (!p || n < 4800) { free(p); return 1; }
  Morceau m = {p, n, 1, 0};
  if (!boucleExacte) {  // coupe ce qui est sous -50 dB aux deux bouts
    long long a = 0, b = n; const int s = 104; while (a < n && abs(p[a * 2]) < s && abs(p[a * 2 + 1]) < s) ++a; while (b > a && abs(p[b * 2 - 2]) < s && abs(p[b * 2 - 1]) < s) --b;
    if (b - a > 48000) { if (a) memmove(p, p + a * 2, (b - a) * 4); m.n = b - a; m.fondu = 48000 / 20; }
  }
  double e = 0; for (long long i = 0; i < m.n; i += 7) e += (double)p[i * 2] * p[i * 2]; e = sqrt(e / (m.n / 7 + 1)) / 32768; m.norme = e > 1e-4 ? (float)(.16 / e) : 1; if (m.norme > 2.5f) m.norme = 2.5f;  // meme niveau pour tous les morceaux
  ma_mutex_lock(&g_mx); short* vieux = g_m.p; g_m = m; g_pos = 0; g_g = 0; ma_mutex_unlock(&g_mx); free(vieux);
  return Son_Ouvrir();
}
