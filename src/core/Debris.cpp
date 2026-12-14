//
// Created by Loter on 09/12/2026.
//

#include "Debris.h"

Debris::Debris
(
    std::string id,
    std::string name,
    std::string originVesselName,
    double mass,
    std::unique_ptr<Orbit> orbit
)
: SpaceObject
(
    std::move(id), std::move(name), std::move(orbit)),
    m_originVesselName(std::move(originVesselName)),
    m_mass(mass),
    m_isVisibleInMap(true)
{
    if (!m_orbit) {
        throw std::invalid_argument("Debris object created without valid orbit");
    }
    if (m_mass <= 0.0) {
        throw std::invalid_argument("Debris mass must be positive.");
    }
}