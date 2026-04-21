#ifndef VEC2_HPP
#define VEC2_HPP

#include <cmath>
#include <iostream>

/// @brief Vecteur 2D pour positions et directions
struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;

    /// @brief Constructeur par defaut
    constexpr Vec2() = default;

    /// @brief Constructeur avec coordonnees
    /// @param px Coordonnee X
    /// @param py Coordonnee Y
    constexpr Vec2(float px, float py) : x(px), y(py) {}

    //  Operateurs arithmetiques 

    constexpr Vec2 operator+(Vec2 other) const {
        return {x + other.x, y + other.y};
    }

    constexpr Vec2 operator-(Vec2 other) const {
        return {x - other.x, y - other.y};
    }

    constexpr Vec2 operator*(float scalar) const {
        return {x * scalar, y * scalar};
    }

    constexpr Vec2& operator+=(Vec2 other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    constexpr Vec2& operator-=(Vec2 other) {
        x -= other.x;
        y -= other.y;
        return *this;
    }

    constexpr Vec2& operator*=(float scalar) {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    //Mesure et fonc utiles

    /// @brief Norme au carre (evite un sqrt pour comparer des distances)
    constexpr float length_squared() const {
        return x * x + y * y;
    }

    /// @brief Norme (longueur) du vecteur
    float length() const {
        return std::sqrt(length_squared());
    }

    /// @brief Retourne un vecteur unitaire de meme direction
    [[nodiscard]] Vec2 normalized() const {
        float len = length();
        if (len < 1e-6f) return {0.0f, 0.0f};
        return {x / len, y / len};
    }

    /// @brief Distance vers un autre point
    /// @param other Point cible
    float distance_to(Vec2 other) const {
        return (*this - other).length();
    }

    /// @brief Distance au carre vers un autre point
    /// @param other Point cible
    constexpr float distance_squared_to(Vec2 other) const {
        return (*this - other).length_squared();
    }

    /// @brief Angle en radians
    float angle() const {
        return std::atan2(y, x);
    }

    /// @brief Produit scalaire avec un autre vecteur
    constexpr float dot(Vec2 other) const {
        return x * other.x + y * other.y;
    }

};

/// @brief Multiplication scalaire commutative : scalar * vec
inline constexpr Vec2 operator*(float scalar, Vec2 v) {
    return {v.x * scalar, v.y * scalar};
}

/// @brief Affichage pour debug
inline std::ostream& operator<<(std::ostream& os, Vec2 v) {
    return os << "Vec2(" << v.x << ", " << v.y << ")";
}

#endif // VEC2_HPP
