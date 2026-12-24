#include "stockage.h"
#include <Preferences.h>

static const char *ESPACE = "figurine";

void chargerTout(Config &c, Souvenirs &s, Acces &a) {
  Preferences p;
  if (!p.begin(ESPACE, true)) return;  // premier démarrage : valeurs par défaut
  c.rotation = p.getUChar("rot", 0);   // réglages de la première version du programme
  c.volume = p.getUChar("vol", c.volume);
  // Un ancien réglage plus court ne remplit que le début : les nouveautés gardent leur défaut.
  if (p.isKey("config")) {
    const size_t n = p.getBytesLength("config");
    if (n && n <= sizeof c) p.getBytes("config", &c, sizeof c);
  }
  if (p.isKey("souvenirs") && p.getBytesLength("souvenirs") <= sizeof s) p.getBytes("souvenirs", &s, sizeof s);
  a.ssid = p.getString("ssid", "");
  a.motDePasse = p.getString("mdp", "");
  a.motDePasseOta = p.getString("ota", "");
  a.aVerifier = p.getBool("verif", false);
  p.end();
  c.prenom[sizeof c.prenom - 1] = c.ville[sizeof c.ville - 1] = 0;
  c.messages[sizeof c.messages - 1] = c.reveilTexte[sizeof c.reveilTexte - 1] = 0;
  c.rotation &= 3;
  c.volume = min<uint8_t>(c.volume, 100);
}

void enregistrerConfig(const Config &c) {
  Preferences p;
  if (p.begin(ESPACE, false)) p.putBytes("config", &c, sizeof c), p.end();
}

void enregistrerSouvenirs(const Souvenirs &s) {
  Preferences p;
  if (p.begin(ESPACE, false)) p.putBytes("souvenirs", &s, sizeof s), p.end();
}

void enregistrerAcces(const Acces &a) {
  Preferences p;
  if (!p.begin(ESPACE, false)) return;
  p.putString("ssid", a.ssid);
  p.putString("mdp", a.motDePasse);
  p.putString("ota", a.motDePasseOta);
  p.putBool("verif", a.aVerifier);
  p.end();
}
