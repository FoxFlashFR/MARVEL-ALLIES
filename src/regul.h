// Choix du palier d'images par seconde quand l'ecran est a frequence fixe : on ne garde que des valeurs qui tombent juste (180, 90, 60 sur 180 Hz).
struct Regul {
  int c[8], n = 0, i = 0, hz = 60; double bas = 0, haut = 0, attente = 6, montee = -1e9;
  void Debut(int ecran, int maxi) {  // paliers du plus haut au plus bas, jamais sous 60
    static const int l[] = {240, 180, 144, 120, 90, 60}; hz = ecran; n = 0; for (int v : l) if (v <= hz + 1 && (maxi <= 0 || v <= maxi) && (hz + 1) % v <= 1) c[n++] = v; if (!n) c[n++] = 60; i = 0;
  }
  int Palier() const { return c[i]; }
  // possible : images par seconde que la carte pourrait tenir (0 si inconnu). Rend true si le palier change.
  bool Pas(double t, double dt, double fps, double possible) {
    if (fps < 25) { bas = haut = 0; return false; }  // chargement, menu fige
    bool ecran = c[i] >= hz - 1; double seuil = ecran ? .80 : .94;
    bas = fps < c[i] * seuil ? bas + dt : 0;
    if (bas >= 1.5 && i + 1 < n) { int k = i + 1; while (k + 1 < n && fps < c[k] * (c[k] > 60 ? 1.0 : 0)) ++k; attente = t - montee < 20 ? (attente < 60 ? attente * 2 : 90) : 6; i = k; bas = haut = 0; return true; }
    if (!i) { haut = 0; return false; }
    int k = i; for (int j = 0; j < i; ++j) if (possible >= c[j] * (c[j] >= hz - 1 ? .88 : 1.12)) { k = j; break; }
    haut = k < i ? haut + dt : 0; if (haut >= attente) { i = k; montee = t; bas = haut = 0; return true; }
    return false;
  }
};
