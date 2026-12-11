//
// Created by Loter on 09/12/2026.
//

#ifndef APSIS_CELESTIALOBJECT_H
#define APSIS_CELESTIALOBJECT_H

#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <utility>
#include "SpaceObject.h"


class CelestialBody:public SpaceObject {
    ObjectType m_bodyType;
    double m_mass; //mass (kg)
    double m_radius; //physical radius (m)
    double m_soiRadius; //radius of sphere of influence (m)
    double m_axialTilt; //axial tilt (rad)
    double m_rotationalPeriod; //rotation period (s)
    std::string m_hexColor; //object hex color in ui
    std::vector<SpaceObject*> m_satellites; //vector containing orbiting childrens

public:
    //CONSTANT: gravitational constant
    static constexpr double G = 6.67430e-11;

    CelestialBody
    (
    std::string id,
    std::string name,
    ObjectType bodyType,
    double mass,
    double radius,
    double soiRadius,
    std::string hexColor,
    std::unique_ptr<Orbit> orbit = nullptr,
    double axialTilt = 0.0,
    double rotationalPeriod = 86400.0 //default value set to 24h
    );

    ObjectType getType() const override{return m_bodyType;}

    //PARAMETER: standard gravitational parameter
    double getGravitationalParameter() const {return G*m_mass;}

    //getters
    double getMass() const {return m_mass;}
    double getRadius() const {return m_radius;}
    double getSoiRadius() const {return m_soiRadius;}
    double getAxialTilt() const {return m_axialTilt;}
    double getRotationalPeriod() const {return m_rotationalPeriod;}
    const std::string& getHexColor() const {return m_hexColor;}

    double getRotationalAngleAtTime(double simtime) const;

    //UI orbiting children management
    void addSatellite(SpaceObject* satellite);
    void removeSatellite(const SpaceObject* satellite);
    const std::vector<SpaceObject*>& getSatellites() const {return m_satellites;};
};

#endif //APSIS_CELESTIALOBJECT_H
