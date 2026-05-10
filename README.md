# Infinitode 2 light

Tower defense en C++20 / SDL2. Projet de programmation avancée, M1 SIRIS.

Auteurs : Flavien Marteau, Loïc Waltzing.

## Prérequis

- CMake 3.16+
- Compilateur C++20 (g++ 10+, clang++ 13+)
- SDL2, SDL2_ttf, SDL2_image (paquets `-dev`)

Sur Debian / Ubuntu :

```bash
sudo apt install cmake g++ libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev
```

## Build et lancement

| Cible | Action |
|---|---|
| `make run` | Build le jeu et le lance |
| `make run-tests` | Build le jeu et la suite, exécute `ctest` |
| `make rebuild` | Nuke les `.o` du jeu, reconfigure, rebuild, lance |
| `make rebuild-tests` | Nuke les `.o` des tests, reconfigure, rebuild jeu + tests, exécute `ctest` |
| `make valgrind` | Build le jeu et le lance sous valgrind |
| `make valgrind-tests` | Build jeu + tests, exécute la suite sous valgrind (exit 1 sur fuite) |
| `make editor [MAP=path]` | Build le jeu et lance l'éditeur de cartes |
| `make doxygen` | Génère la doc Doxygen dans `docs/` (nécessite `doxygen`) |
| `make clean` | `cmake --build build --target clean` |

Pour repartir de zéro : `rm -rf build && make run`.

## Mode jeu

Le jeu charge `assets/maps/map.txt` puis enchaîne `map2.txt` et `map3.txt` via le bouton « Niveau suivant » de l'écran de fin.

### Contrôles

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

## Éditeur de cartes

`make editor` lance le mode éditeur sur `assets/maps/new_map.txt` (taille 10x8 si le fichier n'existe pas, sinon les dimensions du fichier sont conservées).

Pour éditer un autre fichier : `make editor MAP=assets/maps/map.txt`.

## Format des fichiers

### Carte ASCII

Une grille de caractères, une ligne par rangée, chaque caractère est une case :

| Caractère | Case |
|---|---|
| `.` | Herbe (vide) |
| `#` | Chemin |
| `T` | Emplacement de tour |
| `S` | Spawn (exactement un par carte) |
| `E` | Sortie (exactement un par carte) |

Les espaces dans une ligne sont ignorés. Toutes les lignes doivent avoir la même largeur. `S` et `E` doivent être reliés par un chemin de cases marchables (`#`, `S`, `E`).

### Vagues `<map>.waves`

Une vague par ligne, format `Type:count:interval` séparés par des espaces.

```
Regular:5:1.5
Regular:8:1.2 Fast:3:1.0
```

Types valides : `Regular`, `Fast`, `Strong`, `Armored`, `Heli`, `Jet`. `count` est mis à l'échelle par `tower_spots / 4`. Lignes vides et tout ce qui suit `#` sont ignorés. Si `<map>.waves` est absent, le jeu retombe sur `assets/waves.txt`, puis sur des vagues hard-codées.

## Tests unitaires

doctest (single-header `external/doctest.h`), sources dans `tests/`. `make run-tests` exécute `ctest --output-on-failure` ; `make valgrind-tests` repasse la suite sous valgrind.

## Crédits

- Sprites : pack [Kenney — Tower Defense Top-Down](https://kenney.nl/assets/tower-defense-top-down) (CC0).
- Police : DejaVu Sans (DejaVu Fonts License).
