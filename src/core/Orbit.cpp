//
// Created by Loter on 09/12/2026.
//

#include "Orbit.h"
#include "CelestialBody.h"
#include <cmath>
#include <numbers>
#include <stdexcept>

Orbit::Orbit(const CelestialBody* parent,
    double semiMajorAxis,
    double eccentricity,
    double inclination,
    double longitudeOfAscendingNode,
    double argumentOfPeriapsisRad,
    double meanAnomalyAtEpoch
    ):m_parentBody(parent),
    m_semiMajorAxis(semiMajorAxis),
    m_eccentricity(eccentricity),
    m_inclination(inclination),
    m_longitudeOfAscendingNode(longitudeOfAscendingNode),
    m_argumentOfPeriapsis(argumentOfPeriapsisRad),
    m_meanAnomalyAtEpoch(meanAnomalyAtEpoch)
    {
        if (!m_parentBody) {
            throw std::invalid_argument("Orbit requires valid CelestialBody");
        }
        if (m_semiMajorAxis <= 0.0) {
            throw std::invalid_argument("SemiMajorAxis must be greater/equal 0");
        }
        if (m_eccentricity < 0.0 || m_eccentricity >= 1.0) {
            throw std::invalid_argument("Eccentricity must be <0.0;1) for orbit to be closed around celestial body");
        }

        const double mu = m_parentBody->getGravitationalParameter();
        m_orbitalPeriod = 2.0*std::numbers::pi * std::sqrt(std::pow(m_semiMajorAxis,3)/mu);
    }

double Orbit::solveKeplerEq(double meanAnomaly) const {
    //meanAnomaly
    constexpr double twoPi = 2.0 * std::numbers::pi;
    double M = std::fmod(meanAnomaly, twoPi);
    if (M < 0.0) M += twoPi;

    double E = (m_eccentricity < 0.8) ? M : std::numbers::pi;

    // Newton-Raphson equation
    constexpr int maxIterations = 30;
    constexpr double tolerance = 1e-10;

    for (int i = 0; i < maxIterations; ++i) {
        double f = E - m_eccentricity * std::sin(E) - M;
        double fPrime = 1.0 - m_eccentricity * std::cos(E);
        double delta = f / fPrime;
        E -= delta;

        if (std::abs(delta) < tolerance) {
            break;
        }
    }
    return E;
}

Vector3D Orbit::perifocalToWorld(double xOrb, double yOrb) const {
    // 3-1-3 Euler rotation: R_z(-Ω) * R_x(-i) * R_z(-ω)
    const double cosO = std::cos(m_longitudeOfAscendingNode);
    const double sinO = std::sin(m_longitudeOfAscendingNode);
    const double cosI = std::cos(m_inclination);
    const double sinI = std::sin(m_inclination);
    const double cosW = std::cos(m_argumentOfPeriapsis);
    const double sinW = std::sin(m_argumentOfPeriapsis);

    // opengl stuff
    double x = (cosO * cosW - sinO * sinW * cosI) * xOrb + (-cosO * sinW - sinO * cosW * cosI) * yOrb;
    double z = (sinO * cosW + cosO * sinW * cosI) * xOrb + (-sinO * sinW + cosO * cosW * cosI) * yOrb;
    double y = (sinW * sinI) * xOrb + (cosW * sinI) * yOrb;

    return {x, y, z};
}

Vector3D Orbit::calculatePositionAtTime(double simTime) const {
    const double n = (2.0 * std::numbers::pi) / m_orbitalPeriod;
    const double M = m_meanAnomalyAtEpoch + n * simTime;

    const double E = solveKeplerEq(M);

    const double xOrb = m_semiMajorAxis * (std::cos(E) - m_eccentricity);
    const double yOrb = m_semiMajorAxis * std::sqrt(1.0 - m_eccentricity * m_eccentricity) * std::sin(E);

    Vector3D relativePos = perifocalToWorld(xOrb, yOrb);
    return m_parentBody->getPosition() + relativePos;
}

Vector3D Orbit::calculateVelocityAtTime(double simTime) const {
    const double mu = m_parentBody->getGravitationalParameter();
    const double n = (2.0 * std::numbers::pi) / m_orbitalPeriod;
    const double M = m_meanAnomalyAtEpoch + n * simTime;
    const double E = solveKeplerEq(M);

    // distance from parent focus: r = a * (1 - e * cos(E))
    const double r = m_semiMajorAxis * (1.0 - m_eccentricity * std::cos(E));
    const double factor = std::sqrt(mu * m_semiMajorAxis) / r;

    //velocity components in 2D perifocal plane
    const double vxOrb = -factor * std::sin(E);
    const double vyOrb =  factor * std::sqrt(1.0 - m_eccentricity * m_eccentricity) * std::cos(E);

    //r\otate to 3D and add parent body's velocity
    Vector3D relativeVel = perifocalToWorld(vxOrb, vyOrb);
    return m_parentBody->getVelocity() + relativeVel;
}

std::vector<Vector3D> Orbit::generateOrbitPathPoints(int segments) const {
    std::vector<Vector3D> points;
    points.reserve(segments + 1);

    const Vector3D parentPos = m_parentBody->getPosition();
    const double b = m_semiMajorAxis * std::sqrt(1.0 - m_eccentricity * m_eccentricity);

    //
    for (int i = 0; i <= segments; ++i) {
        double E = (2.0 * std::numbers::pi * i) / segments;
        double xOrb = m_semiMajorAxis * (std::cos(E) - m_eccentricity);
        double yOrb = b * std::sin(E);

        points.push_back(parentPos + perifocalToWorld(xOrb, yOrb));
    }

    return points;
}

double Orbit::getApoapsis() const {
    return m_semiMajorAxis * (1.0 + m_eccentricity);
}

double Orbit::getPeriapsis() const {
    return m_semiMajorAxis * (1.0 - m_eccentricity);
}

double Orbit::getInclinationDegrees() const {
    return m_inclination * (180.0 / std::numbers::pi);
}
