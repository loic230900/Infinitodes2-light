#ifndef ENTITY_LIST_HPP
#define ENTITY_LIST_HPP

#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

/// @brief Conteneur ownership-exclusif d'entites polymorphes.
///        Encapsule le pattern recurrent vector<unique_ptr<T>> + erase/remove_if
///        partage par les 4 listes de Partie (towers, enemies, projectiles,
///        modifiers). N'expose que ce que Partie utilise reellement ; pour les
///        APIs externes qui prennent encore vector<unique_ptr<T>>& (Tower::update,
///        Wave::update, Enemy::on_death...), passer raw().
template <typename T>
class EntityList {
public:
    using Storage = std::vector<std::unique_ptr<T>>;

    EntityList() = default;
    EntityList(const EntityList&)            = delete;
    EntityList& operator=(const EntityList&) = delete;
    EntityList(EntityList&&)                 = default;
    EntityList& operator=(EntityList&&)      = default;

    void add(std::unique_ptr<T> entity) {
        items_.push_back(std::move(entity));
    }

    /// @brief Supprime toutes les entites pour lesquelles pred(*entity) == true.
    ///        Retourne le nombre d'entites supprimees.
    template <typename Pred>
    std::size_t erase_if(Pred pred) {
        const std::size_t before = items_.size();
        items_.erase(
            std::remove_if(items_.begin(), items_.end(),
                [&pred](const std::unique_ptr<T>& p) { return pred(*p); }),
            items_.end());
        return before - items_.size();
    }

    void clear() { items_.clear(); }

    /// @brief Acces au vector sous-jacent. Pour les APIs externes encore
    ///        typees vector<unique_ptr<T>>& et pour les operations rares
    ///        (back(), find_if non encapsule, etc.).
    const Storage& raw() const { return items_; }
    Storage&       raw()       { return items_; }

    auto begin()       { return items_.begin(); }
    auto end()         { return items_.end();   }
    auto begin() const { return items_.begin(); }
    auto end()   const { return items_.end();   }

    std::size_t size()  const { return items_.size();  }
    bool        empty() const { return items_.empty(); }

private:
    Storage items_;
};

#endif
