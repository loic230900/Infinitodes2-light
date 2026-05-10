#include "world/Map.hpp"
#include "render/Renderer.hpp"
#include "Unreachable.hpp"
#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <array>
#include <cassert>
#include <ranges>
#include <SDL2/SDL.h>
#include "render/Texture.hpp"

Map::Map(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()){
        throw std::runtime_error("Impossible d'ouvrir la carte: " + filepath);
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::vector<CaseType> row;
        for(char c: line) {
            if (c == ' ') continue;
            row.push_back(char_to_case(c));
        }

        if (!grid_.empty()) {
            assert(static_cast<int>(row.size()) == width_ && "Toutes les lignes doivent avoir la meme largeur");
        } else {
            width_ = static_cast<int>(row.size());
        }

        grid_.push_back(std::move(row));
    }

    height_ = static_cast<int>(grid_.size());
    assert(height_ > 0 && "La carte ne peut pas etre vide (hauteur)");
    assert(width_ > 0 && "La carte ne peut pas etre vide (largeur)");

    build_paths();
    collect_tower_spots();
}

CaseType Map::char_to_case(char c) {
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

bool Map::is_walkable(CaseType type) {
    return type == CaseType::Path
        || type == CaseType::Spawn
        || type == CaseType::Exit;
}

CaseType Map::case_at(int row, int col) const {
    assert(row >= 0 && row < height_ && "row hors limites");
    assert(col >= 0 && col < width_ && "col hors limites");
    return grid_[row][col];
}

int Map::width() const { return width_; }
int Map::height() const { return height_; }
int Map::case_size() const { return CASE_SIZE; }

const MapPaths& Map::paths() const { return paths_; }
const std::vector<Vec2>& Map::tower_spots() const { return tower_spots_; }

Vec2 Map::grid_to_pixel(int row, int col) const {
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

void Map::build_paths() {
    build_ground_path();

    // Chemin aerien : les volants ne suivent pas le terrain, ils coupent.
    assert(paths_.ground.size() >= 2
           && "Le path terrestre doit etre construit en premier");
    paths_.air = {paths_.ground.front(), paths_.ground.back()};
}

void Map::build_ground_path() {
    auto [start_row, start_col] = find_unique_case(CaseType::Spawn);
    find_unique_case(CaseType::Exit);  // verifier qu'un exit existe

    const std::array<std::pair<int,int>, 4> dirs = {{
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}
    }};

    std::vector<std::pair<int,int>> visited;
    std::vector<Vec2> path;

    visited.push_back({start_row, start_col});
    path.push_back(grid_to_pixel(start_row, start_col));

    int current_row = start_row;
    int current_col = start_col;
    bool reached_exit = false;

    // chemin lineaire suppose : un embranchement donnerait un parcours non
    // deterministe, les cartes du jeu n'en ont pas.
    while (!reached_exit) {
        bool found_next = false;

        for (const auto& [dir_row, dir_col] : dirs) {
            int new_row = current_row + dir_row;
            int new_col = current_col + dir_col;

            if (new_row < 0 || new_row >= height_ || new_col < 0 || new_col >= width_) continue;
            if (!is_walkable(grid_[new_row][new_col])) continue;

            auto pos = std::make_pair(new_row, new_col);
            if (std::ranges::find(visited, pos) != visited.end()) continue;

            visited.push_back(pos);
            path.push_back(grid_to_pixel(new_row, new_col));
            current_row = new_row;
            current_col = new_col;
            found_next = true;

            if (grid_[new_row][new_col] == CaseType::Exit) {
                reached_exit = true;
            }
            break;
        }

        if (!found_next) {
            throw std::runtime_error("Chemin interrompu: pas de voisin marchable");
        }
    }

    paths_.ground = std::move(path);
}

void Map::collect_tower_spots() {
    for (const auto& [r, c] : find_cases(CaseType::TowerSpot)) {
        tower_spots_.push_back(grid_to_pixel(r, c));
    }
}

std::unique_ptr<Map> Map::empty(int width, int height) {
    assert(width > 0 && height > 0 && "Dimensions de carte invalides");
    auto map = std::make_unique<Map>();
    map->width_ = width;
    map->height_ = height;
    map->grid_.assign(height, std::vector<CaseType>(width, CaseType::Empty));
    return map;
}

void Map::set_case(int row, int col, CaseType type) {
    assert(row >= 0 && row < height_ && "row hors limites");
    assert(col >= 0 && col < width_ && "col hors limites");
    grid_[row][col] = type;
    try_rebuild();
}

bool Map::is_playable() const {
    return paths_.ground.size() >= 2;
}

char Map::case_to_char(CaseType type) noexcept {
    switch (type) {
        case CaseType::Empty: return '.';
        case CaseType::Path: return '#';
        case CaseType::TowerSpot: return 'T';
        case CaseType::Spawn: return 'S';
        case CaseType::Exit: return 'E';
    }
    unreachable("case_to_char: CaseType inconnu");
}

void Map::save_to_file(const std::string& path) const {
    std::ofstream out(path);
    if (!out.is_open()) {
        throw std::runtime_error("Impossible d'ecrire la carte: " + path);
    }
    for (int r = 0; r < height_; ++r) {
        for (int c = 0; c < width_; ++c) {
            out << case_to_char(grid_[r][c]);
        }
        out << '\n';
    }
}

void Map::try_rebuild() {
    paths_.ground.clear();
    paths_.air.clear();
    tower_spots_.clear();

    int spawn = 0;
    int exit = 0;
    for (int r = 0; r < height_; ++r) {
        for (int c = 0; c < width_; ++c) {
            if (grid_[r][c] == CaseType::Spawn) ++spawn;
            else if (grid_[r][c] == CaseType::Exit) ++exit;
        }
    }
    collect_tower_spots();
    if (spawn != 1 || exit != 1) return;

    try {
        build_paths();
    } catch (const std::runtime_error&) {
        paths_.ground.clear();
        paths_.air.clear();
    }
}

void Map::set_sprites(std::shared_ptr<Texture> grass, std::shared_ptr<Texture> path,
                      std::shared_ptr<Texture> spot) {
    grass_sprite_ = std::move(grass);
    path_sprite_ = std::move(path);
    spot_sprite_ = std::move(spot);
}

void Map::render(Renderer& renderer) const {
    for (int r = 0; r < height_; ++r) {
        for (int c = 0; c < width_; ++c) {
            const SDL_Rect rect{.x = c * CASE_SIZE, .y = r * CASE_SIZE,
                                .w = CASE_SIZE, .h = CASE_SIZE};
            const CaseType type = grid_[r][c];

            // fond : grass sous Empty/TowerSpot, path_sprite sous Path/Spawn/Exit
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
                // fallback couleurs si sprite non charge
                switch (type) {
                    case CaseType::Empty:
                        SDL_SetRenderDrawColor(renderer.get(), 34, 139, 34, 255);
                        break;
                    case CaseType::Path:
                        SDL_SetRenderDrawColor(renderer.get(), 210, 180, 140, 255);
                        break;
                    case CaseType::TowerSpot:
                        SDL_SetRenderDrawColor(renderer.get(), 160, 160, 160, 255);
                        break;
                    case CaseType::Spawn:
                        SDL_SetRenderDrawColor(renderer.get(), 70, 130, 180, 255);
                        break;
                    case CaseType::Exit:
                        SDL_SetRenderDrawColor(renderer.get(), 180, 60, 60, 255);
                        break;
                }
                SDL_RenderFillRect(renderer.get(), &rect);
            }

            // overlays : socle sur TowerSpot, teinte sur Spawn et Exit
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
