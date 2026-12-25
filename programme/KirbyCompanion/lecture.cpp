#include "lecture.h"
#include <cJSON.h>
#include <string.h>

static void copier(char *dest, size_t taille, const char *s) {
  size_t n = s ? strlen(s) : 0;
  if (n >= taille) {
    n = taille - 1;
    while (n > 0 && (s[n] & 0xC0) == 0x80) --n;  // ne pas couper une lettre accentuée
  }
  if (n) memcpy(dest, s, n);
  dest[n] = 0;
}

static const char *chaine(const cJSON *o, const char *cle) {
  const cJSON *v = cJSON_GetObjectItemCaseSensitive(o, cle);
  return cJSON_IsString(v) ? v->valuestring : "";
}

static uint32_t entier(const cJSON *o, const char *cle) {
  const cJSON *v = cJSON_GetObjectItemCaseSensitive(o, cle);
  return cJSON_IsNumber(v) && v->valuedouble > 0 ? uint32_t(v->valuedouble) : 0;
}

bool lireLecture(const char *json, EtatSpotify &e, char *image, size_t taille) {
  image[0] = 0;
  cJSON *racine = cJSON_Parse(json);
  const cJSON *morceau = cJSON_GetObjectItemCaseSensitive(racine, "item");
  if (!cJSON_IsObject(morceau)) {  // publicité, ou rien en cours
    cJSON_Delete(racine);
    return false;
  }
  e.joue = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(racine, "is_playing"));
  e.progres = entier(racine, "progress_ms");
  e.duree = entier(morceau, "duration_ms");
  copier(e.titre, sizeof e.titre, chaine(morceau, "name"));

  const cJSON *album = cJSON_GetObjectItemCaseSensitive(morceau, "album");
  if (!cJSON_IsObject(album)) album = cJSON_GetObjectItemCaseSensitive(morceau, "show");  // podcast
  copier(e.album, sizeof e.album, chaine(album, "name"));

  char noms[200] = "";
  size_t n = 0;
  const cJSON *a;
  cJSON_ArrayForEach(a, cJSON_GetObjectItemCaseSensitive(morceau, "artists")) {
    const char *nom = chaine(a, "name");
    if (n + strlen(nom) + 3 > sizeof noms) break;
    if (n) strcpy(noms + n, ", "), n += 2;
    strcpy(noms + n, nom);
    n += strlen(nom);
  }
  copier(e.artiste, sizeof e.artiste, noms);

  // La plus petite pochette qui reste assez grande pour l'écran
  const cJSON *i, *images = cJSON_GetObjectItemCaseSensitive(album, "images");
  if (!cJSON_GetArraySize(images)) images = cJSON_GetObjectItemCaseSensitive(morceau, "images");
  uint32_t mieux = 0;
  cJSON_ArrayForEach(i, images) {
    const char *u = chaine(i, "url");
    uint32_t l = entier(i, "width");
    if (!l) l = 300;
    const bool assez = l >= COTE_POCHETTE, avant = mieux >= COTE_POCHETTE;
    if (strlen(u) >= taille || (mieux && !(assez ? !avant || l < mieux : !avant && l > mieux))) continue;
    mieux = l;
    strcpy(image, u);
  }
  cJSON_Delete(racine);
  return true;
}
