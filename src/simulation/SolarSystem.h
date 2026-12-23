//
// Created by Loter on 14/12/2026.
//

#ifndef APSIS_SOLARSYSTEM_H
#define APSIS_SOLARSYSTEM_H

#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QString>


#include "../core/SpaceObject.h"
#include "../core/CelestialBody.h"
#include "../core/Orbit.h"
#include "../core/Spacecraft.h"
#include "../core/Debris.h"

class SolarSystem {
    std::vector<std::unique_ptr<SpaceObject>> m_objects; //master ownership of all objects
    CelestialBody* m_centralStar;                      //pointer to root star
    double m_simulationTime;                           // simulation time in s
    double m_timeWarpMultiplier;                       //simulation speed multiplier (1x, 10x, 1000x, etc.)
    bool m_isPaused;

public:
    SolarSystem();

    //progresses simulation time by (realDeltaTime * m_timeWarpMultiplier) and updates all objects
    void step(double realDeltaTime);

    //adds an object and sets m_centralStar if Star and registers it with its parent CelestialBody
    SpaceObject* addObject(std::unique_ptr<SpaceObject> object);

    //populates simulation with real Solar System
    void loadRealSolarSystem();

    //custom planetary/spacecraft setup from a JSON file (returns true on success)
    bool loadFromJsonFile(const std::string& filePath, std::string* errorMessage = nullptr);

    //simulation time and warp controls
    void setTimeWarp(double multiplier);
    double getTimeWarp() const { return m_timeWarpMultiplier; }

    void setPaused(bool paused) { m_isPaused = paused; }
    bool isPaused() const { return m_isPaused; }
    void togglePause() { m_isPaused = !m_isPaused; }

    double getSimulationTime() const { return m_simulationTime; }

    //queries
    const std::vector<std::unique_ptr<SpaceObject>>& getAllObjects() const { return m_objects; }
    CelestialBody* getCentralStar() const { return m_centralStar; }
    SpaceObject* findObjectById(const std::string& id) const;
};


#endif //APSIS_SOLARSYSTEM_H
