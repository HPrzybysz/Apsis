//
// Created by Loter on 09/12/2026.
//

#include "CelestialBody.h"

CelestialBody::CelestialBody
(
    std::string id,
    std::string name,
    ObjectType bodyType,
    double mass,
    double radius,
    double soiRadius,
    std::string hexColor,
    std::unique_ptr<Orbit> orbit,
    double axialTiltRad,
    double rotationalPeriodSec
    ): SpaceObject(std::move(id), std::move(name), std::move(orbit)),
          m_bodyType(bodyType),
          m_mass(mass),
          m_radius(radius),
          m_soiRadius(soiRadius),
          m_axialTilt(axialTiltRad),
          m_rotationalPeriod(rotationalPeriodSec),
          m_hexColor(std::move(hexColor))
{
    if (bodyType != ObjectType::Star && bodyType != ObjectType::Planet && bodyType != ObjectType::Moon) {
        throw std::invalid_argument("CelestialBody must be of type Star, Planet or Moon");
    }
    if (m_mass<=0.0 || m_radius<=0.0) {
        throw std::invalid_argument("CelestialBody mass and radius have to be positive");
    }
}

double CelestialBody::getRotationalAngleAtTime(double simTime) const {
    if (m_rotationalPeriod == 0.0) {
        return 0.0;
    }
    constexpr double twoPi = 2.0 * std::numbers::pi;
    //fmod - rest from floating point number division
    return std::fmod((simTime / m_rotationalPeriod) * twoPi, twoPi);
}

void CelestialBody::addSatellite(SpaceObject* satellite) {
    if (satellite && std::find(m_satellites.begin(), m_satellites.end(), satellite) == m_satellites.end()) {
        m_satellites.push_back(satellite);
    }
}

void CelestialBody::removeSatellite(const SpaceObject* satellite) {
    m_satellites.erase(std::remove(m_satellites.begin(), m_satellites.end(), satellite), m_satellites.end());
}
