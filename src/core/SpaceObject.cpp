//
// Created by Loter on 09/12/2026.
//

#include "SpaceObject.h"
#include "CelestialBody.h"
#include "utility"

SpaceObject::SpaceObject(std::string id, std::string name, std::unique_ptr<Orbit> orbit):
m_id(std::move(id)), m_name(std::move(name)), m_position(Vector3D::zero()), m_velocity(Vector3D::zero()), m_orbit(std::move(orbit))
{
    if (m_orbit) {
        update(0.0);
    }
}

void SpaceObject::update(double time) {
    if (m_orbit) {
        m_position = m_orbit->calculatePositionAtTime(time);
        m_velocity = m_orbit->calculateVelocityAtTime(time);

    }
}

double SpaceObject::getAltitudeAboveParent() const {
    if (!m_orbit || !m_orbit->getParentBody()) {
        return 0.0;
    }

    const CelestialBody* parent = m_orbit->getParentBody();
    //TODO: getPosition() and getRadius()
    //double distanceToCenter = m_position.distanceTo(parent->getPosition());
    //return distanceToCenter - parent->getRadius();
}

