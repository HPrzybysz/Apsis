//
// Created by Loter on 17/12/2026.
//

#include "TelemetryPanel.h"

#include "../core/CelestialBody.h"
#include "../core/Spacecraft.h"
#include "../core/Debris.h"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QFont>
#include <cmath>

TelemetryPanel::TelemetryPanel(QWidget* parent)
    : QWidget(parent),
      m_currentObject(nullptr)
{
    setFixedWidth(280);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(12);

    //header
    m_nameLabel = new QLabel("No object selected", this);
    QFont titleFont = m_nameLabel->font();
    titleFont.setPointSize(13);
    titleFont.setBold(true);
    m_nameLabel->setFont(titleFont);
    m_nameLabel->setWordWrap(true);
    mainLayout->addWidget(m_nameLabel);

    m_typeLabel = new QLabel("Select a body or vessel from the list", this);
    m_typeLabel->setStyleSheet("color: #9CA3AF;");
    mainLayout->addWidget(m_typeLabel);

    // Orbital Parameters Group
    auto* orbitGroup = new QGroupBox("Orbital Telemetry", this);
    auto* orbitForm = new QFormLayout(orbitGroup);

    m_parentLabel      = new QLabel("-", this);
    m_altitudeLabel    = new QLabel("-", this);
    m_velocityLabel    = new QLabel("-", this);
    m_apoapsisLabel    = new QLabel("-", this);
    m_periapsisLabel   = new QLabel("-", this);
    m_inclinationLabel = new QLabel("-", this);
    m_periodLabel      = new QLabel("-", this);

    orbitForm->addRow("Orbiting:",    m_parentLabel);
    orbitForm->addRow("Altitude:",    m_altitudeLabel);
    orbitForm->addRow("Velocity:",    m_velocityLabel);
    orbitForm->addRow("Apoapsis:",    m_apoapsisLabel);
    orbitForm->addRow("Periapsis:",   m_periapsisLabel);
    orbitForm->addRow("Inclination:", m_inclinationLabel);
    orbitForm->addRow("Period:",      m_periodLabel);

    mainLayout->addWidget(orbitGroup);

    //extra info (spacecraft status/fuel or planet mass/radius)
    m_extraGroupBox = new QGroupBox("Object Details", this);
    auto* extraForm = new QFormLayout(m_extraGroupBox);
    m_extraInfo1Label = new QLabel("-", this);
    m_extraInfo2Label = new QLabel("-", this);
    extraForm->addRow("Detail 1:", m_extraInfo1Label);
    extraForm->addRow("Detail 2:", m_extraInfo2Label);
    m_extraGroupBox->setVisible(false);

    mainLayout->addWidget(m_extraGroupBox);
    mainLayout->addStretch();
}

void TelemetryPanel::setTargetObject(const SpaceObject* obj) {
    m_currentObject = obj;
    refreshTelemetry();
}

void TelemetryPanel::refreshTelemetry() {
    if (!m_currentObject) {
        m_nameLabel->setText("No object selected");
        m_typeLabel->setText("-");
        return;
    }

    m_nameLabel->setText(QString::fromStdString(m_currentObject->getName()));

    //object type
    QString typeStr = "Unknown";
    bool isCrashed = false;
    switch (m_currentObject->getType()) {
        case ObjectType::Star:       typeStr = "Star (Central Body)"; break;
        case ObjectType::Planet:     typeStr = "Planet"; break;
        case ObjectType::Moon:       typeStr = "Natural satellite (Moon)"; break;
        case ObjectType::Spacecraft: {
            const auto* ship = dynamic_cast<const Spacecraft*>(m_currentObject);
            if (ship) {
                switch (ship->getStatus()) {
                    case VesselStatus::Active:     typeStr = "Active spacecraft"; break;
                    case VesselStatus::Standby:    typeStr = "Spacecraft (Standby)"; break;
                    case VesselStatus::OutOfFuel:  typeStr = "Spacecraft (Out of Fuel)"; break;
                    case VesselStatus::SignalLost: typeStr = "Spacecraft (Signal Lost)"; break;
                    case VesselStatus::Crashed:
                        typeStr = "Spacecraft (Crashed)";
                        isCrashed = true;
                        break;
                }
            } else {
                typeStr = "Spacecraft";
            }
            break;
        }
        case ObjectType::Debris:     typeStr = "Orbital debris"; break;
    }
    m_typeLabel->setText(typeStr);
    m_typeLabel->setStyleSheet(isCrashed ? "color: #F87171; font-weight: bold;" : "color: #9CA3AF;");

    // Orbital & Live Telemetry
    if (const Orbit* orbit = m_currentObject->getOrbit()) {
        const CelestialBody* parent = orbit->getParentBody();
        m_parentLabel->setText(parent ? QString::fromStdString(parent->getName()) : "-");
        m_altitudeLabel->setText(formatDistance(m_currentObject->getAltitudeAboveParent()));
        m_velocityLabel->setText(formatSpeed(m_currentObject->getVelocity().magnitude()));
        m_apoapsisLabel->setText(formatDistance(orbit->getApoapsis() - (parent ? parent->getRadius() : 0.0)));
        m_periapsisLabel->setText(formatDistance(orbit->getPeriapsis() - (parent ? parent->getRadius() : 0.0)));
        m_inclinationLabel->setText(QString::number(orbit->getInclinationDegrees(), 'f', 2) + "°");
        m_periodLabel->setText(formatDuration(orbit->getOrbitalPeriod()));
    } else {
        m_parentLabel->setText("None (System barycenter)");
        m_altitudeLabel->setText("-");
        m_velocityLabel->setText(formatSpeed(m_currentObject->getVelocity().magnitude()));
        m_apoapsisLabel->setText("-");
        m_periapsisLabel->setText("-");
        m_inclinationLabel->setText("-");
        m_periodLabel->setText("-");
    }

    // Subclass-specific details
    if (m_currentObject->getType() == ObjectType::Spacecraft) {
        const auto* ship = dynamic_cast<const Spacecraft*>(m_currentObject);
        m_extraGroupBox->setTitle("Spacecraft Telemetry");
        m_extraInfo1Label->setText(QString::fromStdString(ship->getMissionName()));
        m_extraInfo2Label->setText(QString::number(ship->getFuelPercentage(), 'f', 1) + "% Fuel");
        m_extraGroupBox->setVisible(true);
    } else if (m_currentObject->getType() == ObjectType::Planet ||
               m_currentObject->getType() == ObjectType::Moon ||
               m_currentObject->getType() == ObjectType::Star) {
        const auto* body = dynamic_cast<const CelestialBody*>(m_currentObject);
        m_extraGroupBox->setTitle("Physical properties");
        m_extraInfo1Label->setText(formatDistance(body->getRadius()) + " radius");
        m_extraInfo2Label->setText(QString::number(body->getMass(), 'e', 3) + " kg");
        m_extraGroupBox->setVisible(true);
    } else {
        m_extraGroupBox->setVisible(false);
    }
}

QString TelemetryPanel::formatDistance(double meters) const {
    double absM = std::abs(meters);
    if (absM >= 1.496e10) {
        return QString::number(meters / 1.495978707e11, 'f', 3) + " AU";
    } else if (absM >= 1.0e6) {
        return QString::number(meters / 1000.0, 'f', 1) + " km";
    }
    return QString::number(meters, 'f', 0) + " m";
}

QString TelemetryPanel::formatSpeed(double metersPerSec) const {
    if (metersPerSec >= 1000.0) {
        return QString::number(metersPerSec / 1000.0, 'f', 2) + " km/s";
    }
    return QString::number(metersPerSec, 'f', 1) + " m/s";
}

QString TelemetryPanel::formatDuration(double seconds) const {
    if (seconds < 3600.0) {
        return QString::number(seconds / 60.0, 'f', 1) + " min";
    } else if (seconds < 86400.0 * 2.0) {
        return QString::number(seconds / 3600.0, 'f', 2) + " hrs";
    } else if (seconds < 86400.0 * 365.25) {
        return QString::number(seconds / 86400.0, 'f', 1) + " days";
    }
    return QString::number(seconds / (86400.0 * 365.25), 'f', 2) + " yrs";
}
