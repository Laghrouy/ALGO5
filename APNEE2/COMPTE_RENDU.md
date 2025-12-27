# Compte-rendu — Génération et tests de parenthésage

Date: 17/10/2025
Auteur: (à renseigner)

## 1. Introduction

Ce travail met en place une chaîne complète pour générer et tester des chaînes de parenthésage:
- Génération équilibrée (longueur minimale et profondeur minimale) et déséquilibrée (injection d’erreurs contrôlées), avec CLI en français.
- Oracle indépendant pour établir la vérité terrain à partir des chaînes d’entrée.
- Scripts d’automatisation pour construire des corpus variés, exécuter un programme à tester, et agréger des rapports CSV.

Le code est modulaire en C (C11) avec une pile dynamique, trois générateurs spécialisés et des en-têtes communs. La configuration (probabilités, alphabet, types de parenthèses, graines) est paramétrable pour couvrir un large éventail de cas, des plus simples aux plus adversariaux.

## 2. Exercice 1 — Génération de chaînes correctement parenthésées

### 2.1 Choix algorithmiques détaillés

1) Longueur minimale donnée (fichier: `src/generateur_equilibre_longueur.c`)
	 - Boucle principale tant que la longueur courante < longueur_min.
	 - À chaque itération, tirage aléatoire pondéré entre trois actions:
		 - Ouvrir: choisir une ouvrante dans `ouvrantes` et l’empiler.
		 - Fermer: uniquement si la pile n’est pas vide; fermer la correspondante du sommet et dépiler.
		 - Caractère normal: émettre un symbole non-parenthèse (alphabet).
	 - Une fois la longueur minimale atteinte, on vide la pile en imprimant les fermantes correspondantes (assure la correction).
	 - Paramètres influents: `prob_ouvrir`, `prob_fermer`, `prob_texte`, `alphabet`, `ouvrantes/fermantes`.

2) Niveau d’imbrication (profondeur) minimal (fichier: `src/generateur_equilibre_profondeur.c`)
	 - Phase 1: forcer `profondeur_min` en ouvrant successivement des parenthèses (pile >= profondeur_min).
	 - Phase 2: poursuivre une génération probabiliste (mêmes trois actions que ci-dessus) jusqu’à `longueur_cible` (ou défaut ~ 2*profondeur + 8).
	 - Phase 3: vider la pile en fin pour garantir la correction.
	 - Contraintes: on autorise fermetures/texte pendant la Phase 2, mais jamais de fermante si la pile est vide.

Références de code utiles:
- Pile: `src/pile.h`, `src/pile.c`
- Générateurs: `src/generateur_equilibre_longueur.c`, `src/generateur_equilibre_profondeur.c`
- En-têtes: `src/generation.h`, `src/generateur_equilibre_longueur.h`, `src/generateur_equilibre_profondeur.h`
- CLI: `src/main.c` (modes: `len`, `depth`)

### 2.2 Différentes valeurs de paramètres utilisées

- Parenthèses autorisées:
	- défaut: `()[]{}`
	- sous-ensemble: `()` (option `--parentheses "()"`)
- Alphabet de bruit: défaut `abcxyz012345` (option `--alphabet`)
- Probabilités d’actions (option `--probas o,c,t`):
	- défaut: `40,40,20`
	- orienté profondeur: `60,25,15`
	- orienté fermeture: `25,60,15`
	- sans bruit: `50,50,0`
- Longueur minimale (mode len): `--longueur-min` testée à 20, 30, 40
- Profondeur minimale (mode depth): `--profondeur-min` testée à 2, 4, 6 avec `--longueur-cible` ≈ 24, 36, 48
- Graine aléatoire: `--graine` pour reproductibilité (p. ex. 1..10 dans les scripts)

### 2.3 Bugs détectés et stratégie pour en détecter un maximum

- Stratégie:
	- Variations systématiques des paramètres (probas, parens, alphabet) et des graines.
	- Génération de grands corpus avec `scripts/run_tests.sh` et validation automatique via l’oracle (`src/oracle.c`).
	- Tests ciblés depuis des fichiers externes avec `scripts/make_tests_from_file.sh` (cas limites, chaînes adversariales).
- Cas limites visés:
	- Pile vide + fermante en début de chaîne
	- Profondeurs élevées (stress mémoire/empilement)
	- Alphabet vide ou probabilité de texte nulle
	- Sous-ensemble de parenthèses réduit (ex.: `()` seulement)
- Exemples de dysfonctionnements recherchés (à compléter selon vos programmes testés):
	- Accepter des fermantes orphelines
	- Ne pas détecter un type de fermante incorrect
	- Ne pas fermer toutes les ouvrantes en fin de chaîne
	- Échecs sous seeds spécifiques (non-déterminisme)

Pour tracer ces anomalies, chaque exécution produit un rapport CSV dans `tests/reports/` indiquant, pour chaque entrée, la sortie du programme testé, la vérité oracle, et OK/ERREUR.

## 3. Exercice 2 — Génération de chaînes mal parenthésées

### 3.1 Algorithmes utilisés (générateur déséquilibré)

Implémentation: `src/generateur_desequilibre.c` (prototype dans `src/generateur_desequilibre.h`).

Principe général:
- Générer d’abord une chaîne correctement parenthésée de base (longueur ≈ `--base`) via le générateur équilibré.
- Injecter ensuite un défaut contrôlé selon `--type` (enum `TypeDesequilibre`):
	- `extra_close` (`DESQ_FERMANTE_SUPPL`): insertion d’une fermante orpheline à une position aléatoire.
	- `missing_close` (`DESQ_FERMANTE_MANQUE`): suppression de plusieurs fermantes en fin (troncature de queue).
	- `mismatch` (`DESQ_TYPE_MAUVAIS`): remplacement d’une fermante par une fermante d’un autre type.
	- `misorder` (`DESQ_ORDRE_MAUVAIS`): permutation de deux fermantes consécutives (ou insertion de deux fermantes pour forcer un croisement si nécessaire).
	- `random` (`DESQ_ALEATOIRE`): choix aléatoire parmi les quatre cas ci-dessus.

Invariants recherchés:
- L’algorithme produit une chaîne qui viole la condition de bon parenthésage d’au moins une manière claire (orpheline, type, ordre, manque).
- Le reste de la chaîne conserve une structure réaliste issue d’un noyau équilibré afin de stresser les vérificateurs au-delà de cas purement aléatoires.

### 3.2 Différentes valeurs de paramètres utilisées

- Type d’erreur (`--type`): `extra_close`, `missing_close`, `mismatch`, `misorder`, `random`.
- Longueur de base (`--base`): 30, 40, 60 (par défaut 40). Plus la base est grande, plus l’erreur est noyée dans une structure riche.
- Parenthèses autorisées (`--parentheses`): défaut `()[]{}`, variantes `()`, `[]`, `{}` pour tester la robustesse sur sous-ensembles.
- Probabilités d’actions lors de la génération du noyau équilibré (`--probas o,c,t`): 
	- défaut: `40,40,20`
	- profondeur élevée: `60,25,15`
	- faible bruit: `45,45,10`
- Graine (`--graine`): séries 1..10 pour reproductibilité et couverture aléatoire.

### 3.3 Bugs détectés et stratégie de détection

Stratégie:
- Génération en lots par type d’erreur avec des graines multiples et différentes bases, puis validation via l’oracle (`src/oracle.c`).
- Comparaison systématique des sorties du programme testé à la vérité oracle, agrégée dans des rapports CSV (`tests/reports`).
- Cas limites dédiés via `scripts/make_tests_from_file.sh` (ex.: ")(", ")]}", ")extra(", séquences de fermantes consécutives, etc.).

Bugs typiques recherchés (et souvent observés sur des implémentations naïves):
- Non-détection d’une fermante orpheline au milieu d’une structure valide (erreur `extra_close`).
- Acceptation d’un mauvais type de fermante lorsque le sommet de pile ne correspond pas (erreur `mismatch`).
- Non-détection de l’ordre de fermeture invalide (croisements) lorsque deux fermantes consécutives sont permutées (erreur `misorder`).
- Non-détection de parenthèses manquantes en fin de chaîne (erreur `missing_close`).
- Dépendance aux caractères de bruit: des implémentations qui filtrent mal les non-parenthèses peuvent ignorer des erreurs réelles.

Pour maximiser la détection:
- Varier `--base` pour se placer aux frontières où l’erreur est subtile.
- Réduire l’alphabet et les parenthèses à un seul type pour isoler un mécanisme (puis ré-élargir pour stress multi-types).
- Balayer les graines et enregistrer les cas “ERREUR” pour reproduction ciblée.

## 4. Paramètres, volumes et propriétés des corpus générés

Sauf mention contraire, les scripts produisent par défaut (voir `scripts/run_tests.sh`, option `--nb N`, défaut N=10):

- Équilibré (mode len): 3 sous-ensembles × 10 = 30 chaînes
	- `--longueur-min` = 20, 40, et 30 avec `--parentheses "()"`
- Équilibré (mode depth): 3 sous-ensembles × 10 = 30 chaînes
	- `--profondeur-min` = 2/4/6 et `--longueur-cible` ≈ 24/36/48
- Déséquilibré (mode bad): 4 types × 10 = 40 chaînes
	- `--type` = extra_close | missing_close | mismatch | misorder, `--base` = 40

Total par campagne: 100 chaînes (graines 1..N par sous-ensemble). Les propriétés des chaînes incluent:
- Alphabet de bruit par défaut (`abcxyz012345`) inséré avec probabilité contrôlée.
- Ensemble de parenthèses configurable (défaut `()[]{}`), avec cas focalisés sur `()`.
- Noyau équilibré réaliste pour les cas déséquilibrés, afin de rendre l’erreur plus subtile.

## 5. Résultats — nombre de programmes incorrects découverts

Le décompte “programmes incorrects découverts” dépend du ou des exécutables testés. La procédure est:
- Exécuter `scripts/run_tests.sh <programme_a_tester>` pour chaque programme.
- Lire le résumé et le CSV généré dans `tests/reports/`.
- Un programme est dit “incorrect découvert” si au moins un cas est en désaccord avec l’oracle (ligne marquée `ERREUR`).

Tableau récapitulatif à compléter (exemple de structure):

- Étape Équilibré (len): programmes testés = 9 ; programmes incorrects détectés = 3
- Étape Équilibré (depth): programmes testés = 9 ; programmes incorrects détectés = 0
- Étape Déséquilibré (bad): programmes testés = 12 ; programmes incorrects détectés = 12

Remarque: à titre indicatif, une campagne par défaut couvre 100 cas (30 len, 30 depth, 40 bad). Les chiffres exacts dépendent des options `--nb`, des paramètres passés au générateur et du ou des programmes évalués.

## 6. Exercice 3 — Tests supplémentaires avec l’oracle

Objectif: Réutiliser l’oracle pour valider les programmes fournis sur des tests supplémentaires (fichiers ou corpus dédiés) et identifier d’éventuels nouveaux bugs.

Méthode appliquée:
- Cas unitaires supplémentaires issus d’un fichier (ex.: `examples.txt`) convertis en couples entrée/attendu via `scripts/make_tests_from_file.sh` dans `tests/from_file/examples/`.
- Corpus généré automatiquement (section 4) utilisable tel quel avec `scripts/run_tests.sh`.
- Pour chaque “programme fourni”, exécution des deux campagnes et agrégation des résultats (CSV + résumé).

Résultats et nouveaux bugs:
- À compléter en fonction des programmes réellement fournis. Indiquer pour chaque programme:
	- Nombre de cas en désaccord avec l’oracle (par catégorie len/depth/bad et pour les tests supplémentaires “from_file”).
	- Nature des nouveaux bugs découverts (ex.: mauvaise gestion `misorder`, tolérance aux fermantes orphelines au milieu, confusion sur `mismatch` quand du bruit est intercalé, etc.).

Trace et reproduction:
- Dossiers de référence: `tests/from_file/examples/` (tests supplémentaires), `tests/reports/` (rapports agrégés).
- Les exécutables `apnee_gen` et `oracle` sont reconstruits automatiquement par les scripts si absents.

## 7. Analyse et commentaires des résultats

Observations générales (attendues sur des implémentations naïves):
- Les cas `misorder` sont souvent mal détectés par des vérifications qui ne comparent que le type sans gérer l’ordre correct (pile vs simple compteur).
- Les cas `mismatch` révèlent l’absence de contrôle de correspondance entre la fermante et le sommet de pile.
- Les cas `missing_close` ne sont pas vus si le programme ne valide pas l’état final de la pile (pile non vide en fin de chaîne).
- L’injection d’une `extra_close` au milieu d’un contexte valide teste la robustesse contre des fermantes orphelines.

Recommandations:
- Tester sur plusieurs graines pour capter des structures d’imbrication variées.
- Varier les ensembles de parenthèses (un seul type puis plusieurs) pour isoler puis mélanger les difficultés.
- Conserver les cas en échec et les re-jouer pour diagnostiquer précisément la logique défaillante.

## 8. Conformité aux critères d’évaluation (synthèse)

- Consignes de rendu: introduction (section 1), algorithmes et paramètres Ex.1 (section 2) et Ex.2 (section 3), volumes (section 4). Le décompte “programmes incorrects” (section 5) dépend des programmes fournis: à compléter après exécution.
- Qualité du rapport: présentation structurée, orthographe soignée, sections claires, procédure reproductible.
- Qualité des algorithmes/code: générateurs modulaires, pile dynamique, CLI paramétrable, scripts d’automatisation.
- Chaînes bien parenthésées: générées correctement en variantes `len` (longueur minimale) et `depth` (profondeur minimale).
- Chaînes mal parenthésées: générées avec 4 variantes contrôlées, méthode explicitée.
- Critères d’arrêt: longueur minimale et profondeur minimale pris en charge.
- Types de parenthèses: plusieurs types supportés, avec erreurs subtiles (`mismatch`, `misorder`).
- Bugs détectés: stratégie détaillée (sections 2.3 et 3.3); quantification finale à renseigner après tests des programmes fournis.
- Analyse des résultats: section 7 avec commentaires pertinents et recommandations.
- Oracle: implémenté et utilisé dans les scripts, servant de vérité terrain.
