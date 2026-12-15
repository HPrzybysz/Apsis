//
// Created by Loter on 14/12/2026.
//

#include "SolarSystem.h"


SolarSystem::SolarSystem()
    : m_centralStar(nullptr),
      m_simulationTime(0.0),
      m_timeWarpMultiplier(1.0),
      m_isPaused(false)
{}

void SolarSystem::step(double realDeltaTime) {
    if (m_isPaused || realDeltaTime <= 0.0) {
        return;
    }

    m_simulationTime += realDeltaTime * m_timeWarpMultiplier;

    //updated in order Star->planet->Moons->spacecraft
    for (auto& obj : m_objects) {
        obj->update(m_simulationTime);
    }
}

SpaceObject* SolarSystem::addObject(std::unique_ptr<SpaceObject> object) {
    if (!object) {
        throw std::invalid_argument("Cannot add null SpaceObject to SolarSystem.");
    }

    SpaceObject* rawPtr = object.get();

    if (rawPtr->getType() == ObjectType::Star) {
        m_centralStar = dynamic_cast<CelestialBody*>(rawPtr); //if doesnt work replace with static_cast
    }

    if (const Orbit* orbit = rawPtr->getOrbit()) {
        auto* parentBody = const_cast<CelestialBody*>(orbit->getParentBody());
        if (parentBody) {
            parentBody->addSatellite(rawPtr);
        }
    }

    rawPtr->update(m_simulationTime);
    m_objects.push_back(std::move(object));
    return rawPtr;
}

void SolarSystem::setTimeWarp(double multiplier) {
    m_timeWarpMultiplier = std::max(0.0, multiplier);
}

SpaceObject* SolarSystem::findObjectById(const std::string& id) const {
    for (const auto& obj : m_objects) {
        if (obj->getId() == id) {
            return obj.get();
        }
    }
    return nullptr;
}

void SolarSystem::loadRealSolarSystem() {
    m_objects.clear();
    m_centralStar = nullptr;
    m_simulationTime = 0.0;

    constexpr double degToRad = std::numbers::pi / 180.0;
    constexpr double AU = 1.495978707e11; //astronomical unit(AU) expressed in meters

    //====================================================================
    //                        Solar System Bodies
    //====================================================================
    //
    //Data from NASA.com and Wikipedia

    // ========================
    // SUN
    // ========================
    auto* sun = static_cast<CelestialBody*>(addObject(std::make_unique<CelestialBody>(
        "star_sun", "Sun", ObjectType::Star,
        1.98847e30, 6.9634e8, 1.0e16, "#FDB813", nullptr, 7.25 * degToRad, 2192832.0
    )));

    // ========================
    // INNER PLANETS & MOONS
    // ========================

    // Mercury
    addObject(std::make_unique<CelestialBody>(
        "planet_mercury", "Mercury", ObjectType::Planet,
        3.3011e23, 2.4397e6, 1.12e8, "#9CA3AF",
        std::make_unique<Orbit>(sun, 0.387098 * AU, 0.205630, 7.005 * degToRad, 48.331 * degToRad, 29.124 * degToRad, 174.796 * degToRad),
        0.034 * degToRad, 5067000.0
    ));

    // Venus
    addObject(std::make_unique<CelestialBody>(
        "planet_venus", "Venus", ObjectType::Planet,
        4.8675e24, 6.0518e6, 6.16e8, "#F59E0B",
        std::make_unique<Orbit>(sun, 0.723332 * AU, 0.006772, 3.39458 * degToRad, 76.680 * degToRad, 54.884 * degToRad, 50.115 * degToRad),
        177.36 * degToRad, -20997360.0
    ));

    //Earth
    auto* earth = static_cast<CelestialBody*>(addObject(std::make_unique<CelestialBody>(
        "planet_earth", "Earth", ObjectType::Planet,
        5.972168e24, 6.371e6, 9.24e8, "#3B82F6",
        std::make_unique<Orbit>(sun, 1.000001018 * AU, 0.0167086, 0.00005 * degToRad, -11.26064 * degToRad, 114.20783 * degToRad, 358.617 * degToRad),
        23.439 * degToRad, 86164.09
    )));

    //Moon
    addObject(std::make_unique<CelestialBody>(
        "moon_luna", "Moon", ObjectType::Moon,
        7.342e22, 1.7374e6, 6.61e7, "#D1D5DB",
        std::make_unique<Orbit>(earth, 3.844e8, 0.0549, 5.145 * degToRad, 125.08 * degToRad, 318.15 * degToRad, 135.27 * degToRad),
        6.68 * degToRad, 2360591.5
    ));

    //Example Earth satellites
    addObject(std::make_unique<Spacecraft>(
        "vessel_iss", "ISS", "International Space Station",
        420000.0, 5000.0,
        std::make_unique<Orbit>(earth, 6.793e6, 0.0005, 51.64 * degToRad, 210.0 * degToRad, 90.0 * degToRad, 0.0),
        VesselStatus::Active
    ));

    addObject(std::make_unique<Spacecraft>(
        "vessel_hst", "Hubble Space Telescope", "STS-31 Observatory",
        11110.0, 0.0,
        std::make_unique<Orbit>(earth, 6.911e6, 0.00028, 28.47 * degToRad, 140.0 * degToRad, 45.0 * degToRad, 1.8),
        VesselStatus::Active
    ));

    // Mars
    auto* mars = static_cast<CelestialBody*>(addObject(std::make_unique<CelestialBody>(
        "planet_mars", "Mars", ObjectType::Planet,
        6.4171e23, 3.3895e6, 5.77e8, "#EF4444",
        std::make_unique<Orbit>(sun, 1.523679 * AU, 0.0934, 1.850 * degToRad, 49.558 * degToRad, 286.502 * degToRad, 19.412 * degToRad),
        25.19 * degToRad, 88642.68
    )));

    // Mars moons:
    addObject(std::make_unique<CelestialBody>(
        "moon_phobos", "Phobos", ObjectType::Moon,
        1.0659e16, 1.1267e4, 1.5e4, "#A8A29E",
        std::make_unique<Orbit>(mars, 9.376e6, 0.0151, 1.093 * degToRad, 164.0 * degToRad, 150.0 * degToRad, 0.5)
    ));

    addObject(std::make_unique<CelestialBody>(
        "moon_deimos", "Deimos", ObjectType::Moon,
        1.4762e15, 6.2e3, 1.0e4, "#D6D3D1",
        std::make_unique<Orbit>(mars, 2.34632e7, 0.00033, 0.93 * degToRad, 339.0 * degToRad, 260.0 * degToRad, 2.1)
    ));

    // ========================
    // OUTER PLANETS AND SOME MOONS
    // ========================

    //Jupiter
    auto* jupiter = static_cast<CelestialBody*>(addObject(std::make_unique<CelestialBody>(
        "planet_jupiter", "Jupiter", ObjectType::Planet,
        1.8982e27, 6.9911e7, 4.82e10, "#F97316",
        std::make_unique<Orbit>(sun, 5.2044 * AU, 0.0489, 1.303 * degToRad, 100.464 * degToRad, 273.867 * degToRad, 20.020 * degToRad),
        3.13 * degToRad, 35730.0
    )));

    //Io, Europa, Ganymede, Callisto
    addObject(std::make_unique<CelestialBody>(
        "moon_io", "Io", ObjectType::Moon,
        8.9319e22, 1.8216e6, 7.8e6, "#FDE047",
        std::make_unique<Orbit>(jupiter, 4.217e8, 0.0041, 0.05 * degToRad, 43.97 * degToRad, 84.12 * degToRad, 0.0)
    ));

    addObject(std::make_unique<CelestialBody>(
        "moon_europa", "Europa", ObjectType::Moon,
        4.7998e22, 1.5608e6, 8.7e6, "#E0F2FE",
        std::make_unique<Orbit>(jupiter, 6.709e8, 0.009, 0.47 * degToRad, 219.1 * degToRad, 88.97 * degToRad, 1.4)
    ));

    addObject(std::make_unique<CelestialBody>(
        "moon_ganymede", "Ganymede", ObjectType::Moon,
        1.4819e23, 2.6341e6, 1.9e7, "#94A3B8",
        std::make_unique<Orbit>(jupiter, 1.0704e9, 0.0013, 0.20 * degToRad, 63.55 * degToRad, 192.4 * degToRad, 3.1)
    ));

    addObject(std::make_unique<CelestialBody>(
        "moon_callisto", "Callisto", ObjectType::Moon,
        1.0759e23, 2.4103e6, 2.9e7, "#64748B",
        std::make_unique<Orbit>(jupiter, 1.8827e9, 0.0074, 0.192 * degToRad, 298.8 * degToRad, 52.64 * degToRad, 4.7)
    ));

    //Saturn
    auto* saturn = static_cast<CelestialBody*>(addObject(std::make_unique<CelestialBody>(
        "planet_saturn", "Saturn", ObjectType::Planet,
        5.6834e26, 5.8232e7, 5.48e10, "#FBBF24",
        std::make_unique<Orbit>(sun, 9.5826 * AU, 0.0565, 2.485 * degToRad, 113.665 * degToRad, 339.392 * degToRad, 317.020 * degToRad),
        26.73 * degToRad, 38361.6
    )));

    //Saturn's moons: Enceladus & Titan
    addObject(std::make_unique<CelestialBody>(
        "moon_enceladus", "Enceladus", ObjectType::Moon,
        1.08022e20, 2.521e5, 9.5e5, "#F8FAFC",
        std::make_unique<Orbit>(saturn, 2.37948e8, 0.0047, 0.019 * degToRad, 330.0 * degToRad, 0.0, 0.8)
    ));

    addObject(std::make_unique<CelestialBody>(
        "moon_titan", "Titan", ObjectType::Moon,
        1.3452e23, 2.5747e6, 3.2e7, "#D97706",
        std::make_unique<Orbit>(saturn, 1.22187e9, 0.0288, 0.34854 * degToRad, 28.06 * degToRad, 180.53 * degToRad, 2.4)
    ));

    //Uranus
    auto* uranus = static_cast<CelestialBody*>(addObject(std::make_unique<CelestialBody>(
        "planet_uranus", "Uranus", ObjectType::Planet,
        8.6810e25, 2.5362e7, 5.18e10, "#38BDF8",
        std::make_unique<Orbit>(sun, 19.2184 * AU, 0.04717, 0.773 * degToRad, 74.006 * degToRad, 96.998857 * degToRad, 142.2386 * degToRad),
        97.77 * degToRad, -62064.0
    )));

    //Uranus moons: Titania & Oberon
    addObject(std::make_unique<CelestialBody>(
        "moon_titania", "Titania", ObjectType::Moon,
        3.400e21, 7.884e5, 3.8e6, "#CBD5E1",
        std::make_unique<Orbit>(uranus, 4.3591e8, 0.0011, 0.34 * degToRad, 167.0 * degToRad, 284.0 * degToRad, 1.1)
    ));

    addObject(std::make_unique<CelestialBody>(
        "moon_oberon", "Oberon", ObjectType::Moon,
        3.076e21, 7.614e5, 4.9e6, "#94A3B8",
        std::make_unique<Orbit>(uranus, 5.8352e8, 0.0014, 0.058 * degToRad, 279.0 * degToRad, 104.0 * degToRad, 3.9)
    ));

    //Neptune
    auto* neptune = static_cast<CelestialBody*>(addObject(std::make_unique<CelestialBody>(
        "planet_neptune", "Neptune", ObjectType::Planet,
        1.02413e26, 2.4622e7, 8.66e10, "#2563EB",
        std::make_unique<Orbit>(sun, 30.11 * AU, 0.008678, 1.770 * degToRad, 131.784 * degToRad, 276.336 * degToRad, 256.228 * degToRad),
        28.32 * degToRad, 57996.0
    )));

    //Neptune moons: Triton (retrograde ~156.8 deg inclination)
    addObject(std::make_unique<CelestialBody>(
        "moon_triton", "Triton", ObjectType::Moon,
        2.139e22, 1.3534e6, 7.0e6, "#FDA4AF",
        std::make_unique<Orbit>(neptune, 3.54759e8, 0.000016, 156.885 * degToRad, 177.6 * degToRad, 220.0 * degToRad, 0.3)
    ));
}

bool SolarSystem::loadFromJsonFile(const std::string& filePath, std::string* errorMessage) {
    QFile file(QString::fromStdString(filePath));
    if (!file.open(QIODevice::ReadOnly)) {
        if (errorMessage) *errorMessage = "Could not open file: " + filePath;
        return false;
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        if (errorMessage) *errorMessage = "JSON Parse Error: " + parseError.errorString().toStdString();
        return false;
    }

    QJsonObject root = doc.object();
    if (!root.contains("objects") || !root["objects"].isArray()) {
        if (errorMessage) *errorMessage = "JSON must contain an 'objects' array.";
        return false;
    }

    m_objects.clear();
    m_centralStar = nullptr;
    m_simulationTime = 0.0;

    constexpr double degToRad = std::numbers::pi / 180.0;
    QJsonArray objectsArray = root["objects"].toArray();

    try {
        for (const QJsonValue& val : objectsArray) {
            if (!val.isObject()) continue;
            QJsonObject obj = val.toObject();

            std::string id = obj["id"].toString().toStdString();
            std::string name = obj["name"].toString().toStdString();
            QString typeStr = obj["type"].toString();

            //optional orbit block parser
            std::unique_ptr<Orbit> orbit = nullptr;
            if (obj.contains("orbit") && obj["orbit"].isObject()) {
                QJsonObject orb = obj["orbit"].toObject();
                std::string parentId = orb["parentId"].toString().toStdString();
                auto* parentBody = dynamic_cast<CelestialBody*>(findObjectById(parentId));

                if (!parentBody) {
                    throw std::runtime_error("Parent body '" + parentId + "' not found for '" + name + "'. Make sure parents are before children in imported JSON.");
                }

                orbit = std::make_unique<Orbit>(
                    parentBody,
                    orb["semiMajorAxis"].toDouble(),
                    orb["eccentricity"].toDouble(0.0),
                    orb["inclinationDeg"].toDouble(0.0) * degToRad,
                    orb["lanDeg"].toDouble(0.0) * degToRad,
                    orb["argPeriapsisDeg"].toDouble(0.0) * degToRad,
                    orb["meanAnomalyDeg"].toDouble(0.0) * degToRad
                );
            }

            if (typeStr == "Star" || typeStr == "Planet" || typeStr == "Moon") {
                ObjectType bodyType = (typeStr == "Star")   ? ObjectType::Star
                                    : (typeStr == "Planet") ? ObjectType::Planet
                                    : ObjectType::Moon;

                addObject(std::make_unique<CelestialBody>(
                    id, name, bodyType,
                    obj["mass"].toDouble(),
                    obj["radius"].toDouble(),
                    obj["soiRadius"].toDouble(1.0e9),
                    obj["hexColor"].toString("#FFFFFF").toStdString(),
                    std::move(orbit),
                    obj["axialTiltDeg"].toDouble(0.0) * degToRad,
                    obj["rotationPeriodSec"].toDouble(86400.0)
                ));
            } else if (typeStr == "Spacecraft") {
                addObject(std::make_unique<Spacecraft>(
                    id, name,
                    obj["missionName"].toString("Unknown Mission").toStdString(),
                    obj["dryMass"].toDouble(1000.0),
                    obj["maxFuelMass"].toDouble(500.0),
                    std::move(orbit),
                    VesselStatus::Active
                ));
            } else if (typeStr == "Debris") {
                addObject(std::make_unique<Debris>(
                    id, name,
                    obj["originVessel"].toString("Unknown").toStdString(),
                    obj["mass"].toDouble(100.0),
                    std::move(orbit)
                ));
            }
        }
    } catch (const std::exception& ex) {
        if (errorMessage) *errorMessage = ex.what();
        return false;
    }

    return true;
}
