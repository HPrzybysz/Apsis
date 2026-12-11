//
// Created by Loter on 09/12/2026.
//

#ifndef APSIS_SPACEOBJECT_H
#define APSIS_SPACEOBJECT_H

#pragma once

#include <string>
#include <memory>
#include "Vector3D.h"
#include "Orbit.h"

enum class ObjectType {
    Star,
    Planet,
    Moon,
    Spacecraft,
    Debris
};

class SpaceObject {
private:
    std::string m_id;
    std::string m_name;

protected:
    Vector3D m_position;               //3D space cords.
    Vector3D m_velocity;               //velocity vector in 3d space
    std::unique_ptr<Orbit> m_orbit;    //root star = 0, valid for all other objects

public:
    SpaceObject(std::string id, std::string name, std::unique_ptr<Orbit> orbit = nullptr);
    virtual ~SpaceObject() = default;

    //poistion and velocity updates of m_orbit
    virtual void update(double simTime);

    //space object as abstract class
    virtual ObjectType getType() const = 0;

    //getters
    const std::string& getId() const { return m_id; }
    const std::string& getName() const { return m_name; }
    Vector3D getPosition() const { return m_position; }
    Vector3D getVelocity() const { return m_velocity; }
    const Orbit* getOrbit() const { return m_orbit.get(); }

    //helper altitude above parent (returns 0.0 if root star)
    double getAltitudeAboveParent() const;
};



#endif //APSIS_SPACEOBJECT_H
