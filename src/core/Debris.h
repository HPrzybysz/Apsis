//
// Created by Loter on 09/12/2026.
//

#ifndef APSIS_DEBRIS_H
#define APSIS_DEBRIS_H

#pragma once
#include <string>
#include <stdexcept>
#include <utility>

#include "SpaceObject.h"

class Debris : public SpaceObject{
    std::string m_originVesselName; //name of parent vessel debris originated from
    double m_mass; //mass in kg
    bool m_isVisibleInMap;

public:
    Debris
    (
      std::string id,
      std::string name,
      std::string originVesselName,
      double mass,
      std::unique_ptr<Orbit> orbit
    );

    ObjectType getType() const override {return ObjectType::Debris;}

    //getters, filters
    const std::string& getOriginVesselName() const {return m_originVesselName;}
    double getMass() const {return m_mass;}

    bool isVisibleInMap() const {return m_isVisibleInMap;}
    void setVisibleInMap(bool visible) {m_isVisibleInMap = visible;}
};


#endif //APSIS_DEBRIS_H
