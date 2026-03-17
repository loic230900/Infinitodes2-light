
## Structure du projet

```
progavancee/
│
├── assets/
│   └── maps/
│       └── map1.txt                 Carte chargée au format ASCII
│
├── include/
│   ├── Game.hpp                     Boucle de jeu principale, gestion de l'état global
│   ├── Map.hpp                      Grille, chemins, emplacements des tours
│   ├── Tower.hpp                    Classe de base des tours (héritée par chaque type)
│   ├── Enemy.hpp                    Classe de base des ennemis (héritée par chaque type)
│   ├── Projectile.hpp               Projectiles tirés par les tours
│   ├── Wave.hpp                     Gestion des vagues d'ennemis
│   ├── Renderer.hpp                 Encapsulation de SDL_Renderer
│   ├── Window.hpp                   Encapsulation de SDL_Window
│   ├── InputHandler.hpp             Gestion des entrées clavier et souris
│   └── Vec2.hpp                     Structure vecteur 2D (position, direction)
│
├── src/
│   ├── main.cpp                     Point d'entrée du programme
│   ├── Game.cpp                     Implémentation de la boucle de jeu
│   ├── Map.cpp                      Chargement et affichage de la carte
│   ├── Tower.cpp                    Logique des tours (ciblage, tir, amélioration)
│   ├── Enemy.cpp                    Déplacement des ennemis le long du chemin
│   ├── Projectile.cpp               Déplacement et collision des projectiles
│   ├── Wave.cpp                     Génération des vagues
│   ├── Renderer.cpp                 Rendu graphique via SDL
│   ├── Window.cpp                   Création et destruction de la fenêtre SDL
│   └── InputHandler.cpp             Traitement des événements SDL
│
└── CMakeLists.txt                   Configuration de la compilation
```

## Compilation


