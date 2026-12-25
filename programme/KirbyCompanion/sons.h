// Petits sons originaux calculés en direct (aucun fichier audio). Testable sur PC.
#pragma once
#include <stdint.h>

enum Son : uint8_t { SON_AUCUN, SON_BONJOUR, SON_CONTENT, SON_BOOP, SON_RONRON,
                     SON_GROGNE, SON_DODO, SON_REVEIL,
                     SON_ETOURDI, SON_POP, SON_RATE, SON_GAGNE, SON_NOTIF, SON_ALARME, SON_FETE,
                     SON_PAGE, SON_ROULE, SON_CROQUE, SON_SOUFFLE, SON_BOING, SON_RIRE,
                     SON_NOTE0, SON_NOTE7 = SON_NOTE0 + 7, NB_SONS };

struct Synthe {
  void jouer(Son s);
  bool actif() const { return pas != nullptr; }
  int16_t echantillon();

 private:
  const struct Pas *pas = nullptr;
  uint32_t n = 0;
  float phase = 0, bruit = 0;
  uint32_t alea = 1;
};
