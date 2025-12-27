#ifndef GENERATEUR_DESEQUILIBRE_H
#define GENERATEUR_DESEQUILIBRE_H

#include <stddef.h>
#include "generation.h"

char *generer_desequilibree(TypeDesequilibre type, size_t longueur_base, const OptionsGeneration *opts, size_t *longueur_sortie);

#endif // GENERATEUR_DESEQUILIBRE_H
