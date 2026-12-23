//
// Created by Loter on 09/12/2026.
//

#include "Spacecraft.h"
#include "CelestialBody.h"

Spacecraft::Spacecraft
(
    std::string id,
    std::string name,
    std::string missionName,
    double dryMass,
    double maxFuelMass,
    std::unique_ptr<Orbit> orbit,
    VesselStatus initialStatus
    )
    : SpaceObject
    (
    std::move(id), std::move(name), std::move(orbit)),
      m_missionName(std::move(missionName)),
      m_dryMass(dryMass),
      m_fuelMass(maxFuelMass),
      m_maxFuelMass(maxFuelMass),
      m_status(initialStatus),
      m_isTracked(true),
      m_impactOffset(Vector3D::zero())
{
    if (!m_orbit) {
        throw std::invalid_argument("Spacecraft object created without valid orbit");
    }
    if (m_dryMass <= 0.0 || m_maxFuelMass < 0.0) {
        throw std::invalid_argument("Spacecraft dry mass and fuel mass must be positive");
    }
}

void Spacecraft::update(double simTime) {
    if (m_status == VesselStatus::Crashed) {
        if (m_orbit && m_orbit->getParentBody()) {
            const CelestialBody* parent = m_orbit->getParentBody();
            m_position = parent->getPosition() + m_impactOffset;
            m_velocity = parent->getVelocity();
        }
        return;
    }

    SpaceObject::update(simTime);

    if (m_orbit && m_orbit->getParentBody() && getAltitudeAboveParent() < 0.0) {
        const CelestialBody* parent = m_orbit->getParentBody();
        Vector3D rel = m_position - parent->getPosition();
        double dist = rel.magnitude();
        double surfaceRadius = parent->getRadius();

        if (dist > 0.0) {
            m_impactOffset = rel * (surfaceRadius / dist);
        } else {
            m_impactOffset = Vector3D(surfaceRadius, 0.0, 0.0);
        }

        m_position = parent->getPosition() + m_impactOffset;
        m_velocity = parent->getVelocity();
        m_status = VesselStatus::Crashed;
    }
}

double Spacecraft::getFuelPercentage() const {
    if (m_maxFuelMass <= 0.0) { return 0.0; }
    return (m_fuelMass / m_maxFuelMass) * 100.0;
}

void Spacecraft::consumeFuel(double amount) {
    if (amount <= 0.0) {return;}

    m_fuelMass = std::max(0.0, m_maxFuelMass - amount); //returns 0.0 if second parameter is negative
    if (m_fuelMass == 0.0 && m_status == VesselStatus::Active) {
        m_status = VesselStatus::OutOfFuel;
    }
}
