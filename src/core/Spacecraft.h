//
// Created by Loter on 09/12/2026.
//

#ifndef APSIS_SPACECRAFT_H
#define APSIS_SPACECRAFT_H


#include <string>
#include <algorithm>
#include <stdexcept>
#include <utility>
#include "SpaceObject.h"

//Can add more
enum class VesselStatus {
    Active,
    Standby,
    OutOfFuel,
    SignalLost,
    Crashed
};

class Spacecraft :public SpaceObject {
    std::string m_missionName;
    double m_dryMass; //vessel dry mass in kg
    double m_fuelMass; //current propellant mass in kg
    double m_maxFuelMass; //max propellant capacity in kg
    VesselStatus m_status;
    bool m_isTracked; //toggle highlighted/priority
    Vector3D m_impactOffset; //offset from parent center after crash

    public:
    Spacecraft
    (
    std::string id,
    std::string name,
    std::string missionName,
    double dryMass,
    double maxFuelMass,
    std::unique_ptr<Orbit> orbit,
    VesselStatus initialStatus = VesselStatus::Active
    );

    ObjectType getType() const override {return ObjectType::Spacecraft;}
    void update(double simTime) override;

    //getters
    const std::string& getMissionName() const {return m_missionName;}
    double getDryMass() const {return m_dryMass;}
    double getFuelMass() const {return m_fuelMass;}
    double getMaxFuelMass() const {return m_maxFuelMass;}
    double getTotalMass() const {return m_dryMass + m_fuelMass;}
    double getFuelPercentage() const;

    //state trackers
    VesselStatus getStatus() const {return m_status;}
    void setStatus(VesselStatus status) {m_status = status;}
    void consumeFuel(double amount); //amount of fuel consumed in kg

    bool isTracked() const {return m_isTracked;}
    void setTracked(bool tracked) {m_isTracked = tracked;}
};


#endif //APSIS_SPACECRAFT_H
