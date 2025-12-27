# Rapport Huffman

## Recapitulatif des actions
Les fichiers initiaux (`origin/huff_encode.c`, `origin/huff_decode.c`) ne contenaient que les prototypes et des `printf("Programme non realise")`. A partir de ces squelettes, les etapes suivantes ont ete realisees pour obtenir les versions completes situees a la racine du depot :
- Implementation totale de `ConstruireTableOcc`, stockage du total d'octets et remise a zero du flux pour preparer les phases suivantes.
- Construction integrale de la file de priorite et de l'arbre de Huffman (fonctions `InitialiserHuffman` et `ConstruireArbre`) a partir de la table d'occurrences.
- Generation de la table des codes (`ConstruireCodeRec` + `ConstruireCode`) avec gestion des cas limites (caractere unique, arbre vide).
- Ecriture du flux encode : serialisation de l'arbre (`EcrireArbre`), ajout d'une en-tete longueur 64 bits, puis emission bit a bit via `bfile`.
- Reprogrammation du decodeur pour lire le meme en-tete, parcourir les bits et reconstruire le texte original caractere par caractere.
- Passage systematique en mode binaire, gestion de toutes les erreurs d'ouverture, et liberation des ressources.
- Campagne de tests automatises sur chaque texte fourni, generation des fichiers encodes/decodes et comparaison byte a byte.

## Utilisation des modules fournis
Par rapport aux squelettes d'origine qui n'utilisaient pas encore ces modules, les versions finales exploitent de maniere concrete chaque composant fourni :
- `arbrebin.{c,h}` sert a representer l'arbre de Huffman, a le serialiser (`EcrireArbre`) avant le flux binaire et a le reconstituer cote decodage (`LireArbre`). Les feuilles contiennent les octets ASCII, les noeuds internes sont crees a mesure que la file de priorite fusionne les sous-arbres.
- `fap.{c,h}` fournit la file a priorites (poids = frequence). Chaque caractere present est insere avec sa frequence, puis on extrait deux noeuds minimum pour construire l'arbre jusqu'a n'avoir plus qu'une racine.
- `bfile.{c,h}` gere desormais tout le flux compresse. Apres l'ecriture de l'arbre et de la longueur, l'encodeur ouvre un `BFILE` en ecriture pour pousser chaque bit du code Huffman ; le decodeur consomme exactement les bits necessaires pour reconstruire `N` symboles.

## Focus fonctions principales
- `huff_decode.c`
	- `Decoder` lit les bits via `bfile.h`, parcourt l'arbre (`arbrebin.h`) depuis la racine et ecrit chaque caractere des qu'une feuille est atteinte. A chaque symbole, la navigation reprend a la racine afin de reconstruire la sequence originale.
- `huff_encode.c`
	- `ConstruireTableOcc` lit le flux ASCII et remplit un tableau de frequences sans dependance modulaire externe.
	- `InitialiserHuffman` cree la file de priorite (`fap.h`) et un noeud (`arbrebin.h`) pour chaque caractere present dans le fichier.
	- `ConstruireArbre` fusionne iterativement les deux priorites minimales en combinant `fap.h` (extraction/insertion) et `arbrebin.h` (creation des noeuds) jusqu'a obtention de l'arbre global.
	- `ConstruireCodeRec` et `ConstruireCode` parcourent recursivement l'arbre (`arbrebin.h`) pour attribuer un 0 aux branches gauches et un 1 aux branches droites, puis stockent ces codes dans `HuffmanCode`.
	- `Encoder` ecrit l'arbre avec `EcrireArbre`, pousse la longueur totale puis encode chaque caractere bit a bit grace a `bfile.h` et aux codes construits.

## Tests et validation
- Commandes utilisees : pour chaque fichier `f`, `./huff_encode f tests/out/<nom>.huff` puis `./huff_decode tests/out/<nom>.huff tests/out/<nom>.decoded`, suivies de `cmp -s f tests/out/<nom>.decoded`. Ces scripts confirment que les nouveaux fichiers sources remplacent avantageusement ceux de `origin/`.
- Jeux de donnees : `candide.txt`, `gargantua.txt`, ainsi que `tests/test1.txt` a `tests/test5.txt`. Les fichiers `test*` couvrent des cas tres courts (surcout d'en-tete), tandis que les deux romans verifient la robustesse sur de gros volumes.
- Resultat : aucun ecart entre fichiers sources et decodes (comparaison byte a byte reussie pour tous les fichiers existants listes ci-dessus).

## Mesures de performance
| Fichier             | Taille originale (o) | Taille encodee (o) | Ratio enc/ori |
|---------------------|----------------------|--------------------|---------------|
| candide.txt         | 201 412              | 119 947            | 0.596         |
| gargantua.txt       | 273 277              | 157 467            | 0.576         |
| tests/test1.txt     | 16                   | 152                | 9.500         |
| tests/test2.txt     | 27                   | 667                | 24.704        |
| tests/test3.txt     | 20                   | 78                 | 3.900         |
| tests/test4.txt     | 118                  | 910                | 7.712         |
| tests/test5.txt     | 80                   | 90                 | 1.125         |

*(mesures obtenues avec `stat -c%s` sur les fichiers originaux et compresses situes dans `tests/out/`)*

## Analyse des performances
- Les deux textes volumineux beneficient d'un gain de 40 a 45 % environ, ce qui est coherent avec la distribution non uniforme des caracteres dans un roman en francais.
- Les fichiers d'exemple tres courts sont moins favorables : l'en-tete (arbre + longueur) domine et provoque mecaniquement une taille superieure a l'original, ce qui etait attendu pour des entrees inferieures a quelques centaines d'octets.
- `tests/test5.txt` illustre un cas limite ou la compression frole l'equilibre (ratio ~ 1.13) : la structure presente encore suffisamment d'entropie pour amortir une partie des metadonnees mais reste trop courte pour un gain net.
- Conclusion : le pipeline Huffman est correct fonctionnellement (tests de regression) et performant sur les fichiers pour lesquels l'algorithme est destine, tout en montrant explicitement le seuil a partir duquel les surcouts d'en-tete deviennent negligeables.
