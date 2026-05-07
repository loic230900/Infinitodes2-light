#ifndef ENTITY_LIST_HPP
#define ENTITY_LIST_HPP

#include <algorithm>
#include <cstddef>
#include <memory>
#include <vector>

/// @brief Conteneur ownership-exclusif d'entites polymorphes. Encapsule le
///        pattern vector<unique_ptr<T>> + erase/remove_if partage par les 4
///        listes de Partie. raw() expose le vector pour les APIs externes
///        encore typees vector<unique_ptr<T>>&.
template <typename T>
class EntityList {
public:
    using Storage = std::vector<std::unique_ptr<T>>;

    EntityList() = default;
    EntityList(const EntityList&) = delete;
    EntityList& operator=(const EntityList&) = delete;
    EntityList(EntityList&&) = default;
    EntityList& operator=(EntityList&&) = default;

    void add(std::unique_ptr<T> entity) {
        items_.push_back(std::move(entity));
    }

    /// @brief Supprime les entites ou pred(*entity) est vrai. Retourne le
    ///        nombre supprime.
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

    /// @brief Vector sous-jacent : APIs externes typees raw, operations rares.
    const Storage& raw() const { return items_; }
    Storage& raw() { return items_; }

    auto begin() { return items_.begin(); }
    auto end() { return items_.end(); }
    auto begin() const { return items_.begin(); }
    auto end() const { return items_.end(); }

    std::size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }

private:
    Storage items_;
};

#endif
