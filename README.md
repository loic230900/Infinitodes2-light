# Infinitode 2 light

Tower defense en C++17 / SDL2. Projet de programmation avancée.

## Prérequis

- CMake 3.16+
- Compilateur C++17 (g++ 9+, clang++ 10+)
- SDL2, SDL2_ttf, SDL2_image (paquets `-dev`)

Sur Debian / Ubuntu :

```bash
sudo apt install cmake g++ libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev
```

## Build et lancement

```bash
make             # build complet (Debug)
make run         # build + lance le jeu
make test        # build + ctest
make clean

make all-game        # build de l'exécutable seul
make all-tests       # build de la suite de tests seule
make rebuild-game    # supprime les .o du jeu et reconstruit
make rebuild-tests   # idem côté tests
make valgrind-game   # jeu sous valgrind
make valgrind-tests  # tests sous valgrind, exit 1 sur fuite definite ou indirect
```

Pour repartir de zéro : `rm -rf build && make`.

Le jeu charge `assets/maps/map.txt` puis enchaîne `map2.txt` et `map3.txt` via le bouton « Niveau suivant » de l'écran de fin.

## Contrôles

| Touche / souris | Effet |
|---|---|
| Flèches, clic gauche sur la grille | Sélection d'un emplacement de tour |
| 1 à 5 | Pose Basic, Sniper, Cannon, Freezing, Antiair |
| 6 à 8 | Place un modificateur Damage, Range, AttackSpeed |
| Clic gauche | Valide un placement, déclenche un bouton du HUD |
| Clic droit | Annule un placement de modificateur en cours |
| U | Améliore la tour sélectionnée |
| Entrée | Lance la vague suivante / saute le countdown |
| Espace | Pause |
| R | Rejouer le niveau (écran de fin) |
| N | Niveau suivant (écran de fin) |
| Échap | Quitte |

## Tests

doctest (single-header `external/doctest.h`), sources dans `tests/`. `make test` exécute `ctest --output-on-failure` ; `make valgrind-tests` repasse la suite sous valgrind.
