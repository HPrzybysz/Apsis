//
// Created by Loter on 09/12/2026.
//

#include "Spacecraft.h"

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
      m_isTracked(true)
{
    if (!m_orbit) {
        throw std::invalid_argument("Spacecraft object created without valid orbit");
    }
    if (m_dryMass <= 0.0 || m_maxFuelMass < 0.0) {
        throw std::invalid_argument("Spacecraft dry mass must be positive and fuel mass must be greater than zero");
    }
}

double Spacecraft::getFuelPercentage() const {
    if (m_maxFuelMass <= 0.0) { return 0.0; }
    return (m_fuelMass / m_maxFuelMass) * 100.0;
}

void Spacecraft::consumeFuel(double amount) {
    if (amount <= 0.0) {return;}

    m_fuelMass = std::max(0.0, m_maxFuelMass - amount); //return 0.0 if second parameter is negative (it returns greater value to say in a nutshell)
    if (m_fuelMass == 0.0 && m_status == VesselStatus::Active) {
        m_status = VesselStatus::OutOfFuel;
    }
}
