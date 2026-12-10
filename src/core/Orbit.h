//
// Created by Loter on 09/12/2026.
//

#ifndef APSIS_ORBIT_H
#define APSIS_ORBIT_H

#include <vector>

#include "CelestialBody.h"
#include "Vector3D.h"

//class CelestialBody; //forward dec.

class Orbit {
private:
    //to be implemented
    const CelestialBody* m_parentBody;
    double m_semiMajorAxis; //'a' (meters)
    double m_eccentricity; // 'e' (range 0-1)
    double m_inclination; // 'i' (radians)
    double m_longitudeOfAscendingNode; // 'Ω' (radians)
    double m_argumentOfPeriapsis; //'ω' (radians)
    double m_meanAnomalyAtEpoch; //'M0' (radians)
    double m_orbitalPeriod; //'T' (s)

    //helper solve for Keplers equation
    double solveKeplerEq(double meanAnomaly) const;

    //helper rotate 2D vector to 3D
    Vector3D perifocalToWorld(double xOrb, double yOrb) const;

    public:
        Orbit(const CelestialBody* parent,
            double semiMajorAxis,
            double eccentricity,
            double inclination,
            double longitudeOfAscendingNode,
            double argumentOfPeriapsisRad,
            double meanAnomalyAtEpoch = 0.0
        );

    Vector3D calculatePositionAtTime(double simTime) const;
    Vector3D calculateVelocityAtTime(double simTime) const;

    // Generates 3D polyline points for rendering the closed orbit loop in OpenGL
    std::vector<Vector3D> generateOrbitPathPoints(int segments = 128) const;

    //Orbital telemetry getters
    double getSemiMajorAxis() const {return m_semiMajorAxis;}
    double getEccentricity() const {return m_eccentricity;}
    double getOrbitalPeriod() const {return m_orbitalPeriod;}
    double getApoapsis() const; // furthest point from central body in meters
    double getPeriapsis() const; // closest ---//--- in meters
    double getInclinationDegrees() const;
    const CelestialBody* getParentBody() const {return m_parentBody;}
};


#endif //APSIS_ORBIT_H
