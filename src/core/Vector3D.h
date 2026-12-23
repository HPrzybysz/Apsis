//
// Created by Loter on 09/12/2026.
//

#ifndef APSIS_VECTOR3D_H
#define APSIS_VECTOR3D_H

#include <cmath>
#include <ostream>
#include <stdexcept>


struct Vector3D {
    double x, y, z;

    constexpr Vector3D() = default;
    constexpr Vector3D(double x, double y, double z) : x(x), y(y), z(z) {}

    //arithmetic operations (operator overloads):
    constexpr Vector3D operator+(const Vector3D& other) const {
        return{x + other.x, y + other.y, z + other.z};
    }

    constexpr Vector3D operator-(const Vector3D& other) const {
        return{x - other.x, y - other.y, z - other.z};
    }

    constexpr Vector3D operator-() const {
        return{-x, -y, -z};
    }

    constexpr Vector3D operator*(double scalar) const {
        return {x * scalar, y * scalar, z * scalar};
    }

    constexpr Vector3D operator/(double scalar) const {
        if(scalar == 0.0) {
            throw std::invalid_argument("Cannot divide by 0");
        }
        return{x / scalar, y / scalar, z / scalar};
    }

    //compound assignments
    constexpr Vector3D& operator+=(const Vector3D& other) {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    constexpr Vector3D& operator-=(const Vector3D& other) {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        return *this;
    }
    constexpr Vector3D& operator*=(double scalar) {
        x *= scalar;
        y *= scalar;
        z *= scalar;
        return *this;
    }

    constexpr bool operator==(const Vector3D& other) const = default;

    constexpr double magnitudeSquared() const {
        return x * x + y * y + z * z;
    }

    double magnitude() const {
        return std::sqrt(magnitudeSquared());
    }

    double distanceTo(const Vector3D& other) const {
        return (*this - other).magnitude();
    }

    Vector3D normalized() const {
        double mag = magnitude();
        if(mag == 0.0) {
            return{0.0, 0.0, 0.0};
        }
        return *this / mag;
    }

    constexpr double dot(const Vector3D& other) const {
        return (x*other.x) + (y*other.y) + (z*other.z);
    }

    constexpr Vector3D cross(const Vector3D& other) const {
        return{
            y * other.z - z * other.y,
            z * other.x - x * other.z,
            x * other.y - y * other.x
        };
    }

    //helpers (some basic vectors)
    static constexpr Vector3D zero() {return{0.0, 0.0, 0.0}; }
    static constexpr Vector3D up() {return {0.0, 1.0, 0.0}; }

};

constexpr Vector3D operator*(double scalar, const Vector3D& vec) {
    return vec * scalar;
}

//debug output stream
inline std::ostream& operator<<(std::ostream& os, const Vector3D& vec) {
    os << "(" << vec.x << ", " << vec.y << ", " << vec.z << ")";
    return os;
}


#endif //APSIS_VECTOR3D_H
