#include "Map.hpp"
#include "Renderer.hpp"
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <array>
#include <cassert>
#include <SDL2/SDL.h>
#include "Texture.hpp"

// construction

Map::Map(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()){
        throw std::runtime_error("Impossible d'ouvrir la carte: " + filepath);
    }

    // lire le fichier ligne par ligne, 
    // convertir les caracteres en CaseType et remplir grid_
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::vector<CaseType> row;
        for(char c: line) {
            if (c == ' ') continue; //espace optionnel pour lisibilite
            row.push_back(char_to_case(c));
        }

        //verifier que toutes les lignes ont meme longeur
        if (!grid_.empty()) {
            assert(static_cast<int>(row.size()) == width_ && "Toutes les lignes doivent avoir la meme largeur");
        } else {
            width_ = static_cast<int>(row.size());
        }

        grid_.push_back(std::move(row));    // move pour eviter copie inutile
    }

    height_ = static_cast<int>(grid_.size());
    assert(height_ > 0 && "La carte ne peut pas etre vide (hauteur)");
    assert(width_ > 0 && "La carte ne peut pas etre vide (largeur)");

    build_path();
    collect_tower_spots();
}

// conversion caractere vers case

CaseType Map::char_to_case(char c){
    switch(c) {
        case '.': return CaseType::Empty;
        case '#': return CaseType::Path;
        case 'T': return CaseType::TowerSpot;
        case 'S': return CaseType::Spawn;
        case 'E': return CaseType::Exit;
        default:
            throw std::runtime_error(std::string("Caractere invalide dans la carte: ") + c);
    }
}

bool Map::is_walkable(CaseType tile){ // case ne marche pas comme nom variable car conflict avec mot cle case
    return tile == CaseType::Path || tile == CaseType::Spawn || tile == CaseType::Exit;
}

// accesseurs

CaseType Map::case_at(int row, int col) const {
    assert(row >= 0 && row < height_ && "row hors limites");
    assert(col >= 0 && col < width_ && "col hors limites");
    return grid_[row][col];
}

int Map::width() const { return width_; }
int Map::height() const { return height_; }
int Map::case_size() const { return CASE_SIZE; }

const std::vector<Vec2>& Map::path() const { return path_; }
const std::vector<Vec2>& Map::tower_spots() const { return tower_spots_; }

// conversions grille/pixel

Vec2 Map::grid_to_pixel(int row, int col) const {
    // on div par par 2 pour centrer le point dans la case
    return Vec2(
        static_cast<float>(col * CASE_SIZE + CASE_SIZE / 2),
        static_cast<float>(row * CASE_SIZE + CASE_SIZE / 2)
    );
}

std::pair<int, int> Map::pixel_to_grid(Vec2 pos) const {
    int col = static_cast<int>(pos.x) / CASE_SIZE;
    int row = static_cast<int>(pos.y) / CASE_SIZE;
    return {row, col};
}

// recherche de cases par type

std::vector<std::pair<int,int>> Map::find_cases(CaseType type) const {
    std::vector<std::pair<int,int>> results;
    for (int r = 0; r < height_; ++r) {
        for (int c = 0; c < width_; ++c) {
            if (grid_[r][c] == type) {
                results.emplace_back(r, c);
            }
        }
    }
    return results;
}

std::pair<int,int> Map::find_unique_case(CaseType type) const {
    auto positions = find_cases(type);
    assert(positions.size() == 1 && "Exactement une case de ce type attendue");
    return positions.front();
}

// construction du chemin

void Map::build_path() {
    auto [start_row, start_col] = find_unique_case(CaseType::Spawn);
    find_unique_case(CaseType::Exit);   // verifier qu'un exit existe

    // directions : haut, bas, gauche, droite
    const std::array<std::pair<int,int>, 4> dirs = {{
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}
    }};

    std::vector<std::pair<int,int>> visited;
    visited.push_back({start_row, start_col});
    path_.push_back(grid_to_pixel(start_row, start_col));   // ajouter le spawn au chemin

    int current_row = start_row;
    int current_col = start_col;
    bool reached_exit = false;

    while (!reached_exit) {
        bool found_next = false;

        for (const auto& [dir_row, dir_col] : dirs) {
            int new_row = current_row + dir_row;
            int new_col = current_col + dir_col;

            // bornes
            if (new_row < 0 || new_row >= height_ || new_col < 0 || new_col >= width_) continue;

            // marchable ?
            if (!is_walkable(grid_[new_row][new_col])) continue;

            // deja visite ?
            auto pos = std::make_pair(new_row, new_col);
            if (std::find(visited.begin(), visited.end(), pos) != visited.end()) continue;

            // avancer
            visited.push_back(pos);
            path_.push_back(grid_to_pixel(new_row, new_col));
            current_row = new_row;
            current_col = new_col;
            found_next = true;

            if (grid_[new_row][new_col] == CaseType::Exit) {
                reached_exit = true;
            }
            break;
        }

        assert(found_next && "Chemin interrompu: pas de voisin marchable");
    }
}

// collecte des emplacements de tours

void Map::collect_tower_spots() {
    for (const auto& [r, c] : find_cases(CaseType::TowerSpot)) {
        tower_spots_.push_back(grid_to_pixel(r, c));
    }
}

void Map::set_sprites(std::shared_ptr<Texture> grass, std::shared_ptr<Texture> path,
                      std::shared_ptr<Texture> spot) {
    grass_sprite_ = std::move(grass);
    path_sprite_  = std::move(path);
    spot_sprite_  = std::move(spot);
}

//rendu
void Map::render(Renderer& renderer) const {
    for (int r = 0; r < height_; ++r) {
        for (int c = 0; c < width_; ++c) {
            const SDL_Rect rect = {c * CASE_SIZE, r * CASE_SIZE, CASE_SIZE, CASE_SIZE};
            const CaseType type = grid_[r][c];

            // 1.couche de base: grass sous Empty/TowerSpot, path sous Path/Spawn/Exit
            const Texture* base = nullptr;
            switch (type) {
                case CaseType::Empty:
                case CaseType::TowerSpot:
                    base = grass_sprite_.get();
                    break;
                case CaseType::Path:
                case CaseType::Spawn:
                case CaseType::Exit:
                    base = path_sprite_.get();
                    break;
            }

            if (base) {
                SDL_RenderCopy(renderer.get(), base->get(), nullptr, &rect);
            } else {
                // fallback : meme palette qu'avant les sprites (pattern Tower/Enemy)
                switch (type) {
                    case CaseType::Empty:     SDL_SetRenderDrawColor(renderer.get(),  34, 139,  34, 255); break;
                    case CaseType::Path:      SDL_SetRenderDrawColor(renderer.get(), 210, 180, 140, 255); break;
                    case CaseType::TowerSpot: SDL_SetRenderDrawColor(renderer.get(), 160, 160, 160, 255); break;
                    case CaseType::Spawn:     SDL_SetRenderDrawColor(renderer.get(),  70, 130, 180, 255); break;
                    case CaseType::Exit:      SDL_SetRenderDrawColor(renderer.get(), 180,  60,  60, 255); break;
                }
                SDL_RenderFillRect(renderer.get(), &rect);
            }

            // 2.overlays : socle sur TowerSpot, marqueur teinte sur Spawn/Exit
            if (type == CaseType::TowerSpot && spot_sprite_) {
                SDL_RenderCopy(renderer.get(), spot_sprite_->get(), nullptr, &rect);
            } else if (type == CaseType::Spawn && base) {
                SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer.get(), 70, 130, 180, 140);
                SDL_RenderFillRect(renderer.get(), &rect);
            } else if (type == CaseType::Exit && base) {
                SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer.get(), 180, 60, 60, 140);
                SDL_RenderFillRect(renderer.get(), &rect);
            }
        }
    }
}
