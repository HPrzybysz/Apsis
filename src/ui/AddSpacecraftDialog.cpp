//
// Created by Loter on 20/12/2026.
//

#include "AddSpacecraftDialog.h"

#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QMessageBox>
#include <QRegularExpression>
#include <cmath>
#include <numbers>

AddSpacecraftDialog::AddSpacecraftDialog(const SolarSystem* system, QWidget* parent)
    : QDialog(parent),
      m_solarSystem(system)
{
    setWindowTitle("Add Custom Spacecraft");
    setMinimumWidth(430);
    setModal(true);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);

    //vessel info
    auto* vesselGroup = new QGroupBox("Spacecraft Details", this);
    auto* vesselForm = new QFormLayout(vesselGroup);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText("e.g. Explorer I");

    m_missionEdit = new QLineEdit(this);
    m_missionEdit->setPlaceholderText("e.g. Orbital reconnaissance");

    m_dryMassSpin = new QDoubleSpinBox(this);
    m_dryMassSpin->setRange(1.0, 1.0e12);
    m_dryMassSpin->setDecimals(1);
    m_dryMassSpin->setSingleStep(500.0);
    m_dryMassSpin->setValue(5000.0);
    m_dryMassSpin->setSuffix(" kg");

    m_fuelMassSpin = new QDoubleSpinBox(this);
    m_fuelMassSpin->setRange(0.0, 1.0e12);
    m_fuelMassSpin->setDecimals(1);
    m_fuelMassSpin->setSingleStep(250.0);
    m_fuelMassSpin->setValue(2000.0);
    m_fuelMassSpin->setSuffix(" kg");

    m_statusCombo = new QComboBox(this);
    m_statusCombo->addItem("Active", static_cast<int>(VesselStatus::Active));
    m_statusCombo->addItem("Standby", static_cast<int>(VesselStatus::Standby));
    m_statusCombo->addItem("Out of Fuel", static_cast<int>(VesselStatus::OutOfFuel));
    m_statusCombo->addItem("Signal Lost", static_cast<int>(VesselStatus::SignalLost));

    vesselForm->addRow("Name:", m_nameEdit);
    vesselForm->addRow("Mission:", m_missionEdit);
    vesselForm->addRow("Dry Mass:", m_dryMassSpin);
    vesselForm->addRow("Fuel Mass:", m_fuelMassSpin);
    vesselForm->addRow("Status:", m_statusCombo);

    mainLayout->addWidget(vesselGroup);

    //keplerian orbit inputs
    auto* orbitGroup = new QGroupBox("Keplerian Orbit", this);
    auto* orbitForm = new QFormLayout(orbitGroup);

    m_parentCombo = new QComboBox(this);

    m_semiMajorAxisSpin = new QDoubleSpinBox(this);
    m_semiMajorAxisSpin->setRange(1.0, 1.0e11);
    m_semiMajorAxisSpin->setDecimals(2);
    m_semiMajorAxisSpin->setSingleStep(100.0);
    m_semiMajorAxisSpin->setValue(7326.65);
    m_semiMajorAxisSpin->setSuffix(" km");
    m_semiMajorAxisSpin->setToolTip("Distance from the center of the parent body.");

    m_eccentricitySpin = new QDoubleSpinBox(this);
    m_eccentricitySpin->setRange(0.0, 0.9999);
    m_eccentricitySpin->setDecimals(4);
    m_eccentricitySpin->setSingleStep(0.01);
    m_eccentricitySpin->setValue(0.0010);

    m_inclinationSpin = new QDoubleSpinBox(this);
    m_inclinationSpin->setRange(0.0, 180.0);
    m_inclinationSpin->setDecimals(2);
    m_inclinationSpin->setSingleStep(1.0);
    m_inclinationSpin->setValue(28.50);
    m_inclinationSpin->setSuffix(" °");

    m_lanSpin = new QDoubleSpinBox(this);
    m_lanSpin->setRange(0.0, 360.0);
    m_lanSpin->setDecimals(2);
    m_lanSpin->setSingleStep(5.0);
    m_lanSpin->setValue(0.0);
    m_lanSpin->setSuffix(" °");
    m_lanSpin->setToolTip("Longitude of the Ascending Node");

    m_argPeriapsisSpin = new QDoubleSpinBox(this);
    m_argPeriapsisSpin->setRange(0.0, 360.0);
    m_argPeriapsisSpin->setDecimals(2);
    m_argPeriapsisSpin->setSingleStep(5.0);
    m_argPeriapsisSpin->setValue(0.0);
    m_argPeriapsisSpin->setSuffix(" °");
    m_argPeriapsisSpin->setToolTip("Argument of Periapsis");

    m_meanAnomalySpin = new QDoubleSpinBox(this);
    m_meanAnomalySpin->setRange(0.0, 360.0);
    m_meanAnomalySpin->setDecimals(2);
    m_meanAnomalySpin->setSingleStep(10.0);
    m_meanAnomalySpin->setValue(0.0);
    m_meanAnomalySpin->setSuffix(" °");
    m_meanAnomalySpin->setToolTip("Mean anomaly at epoch (t = 0).");

    orbitForm->addRow("Parent Body:", m_parentCombo);
    orbitForm->addRow("Semi-Major Axis:", m_semiMajorAxisSpin);
    orbitForm->addRow("Eccentricity:", m_eccentricitySpin);
    orbitForm->addRow("Inclination:", m_inclinationSpin);
    orbitForm->addRow("Asc. Node:", m_lanSpin);
    orbitForm->addRow("Arg. Periapsis:", m_argPeriapsisSpin);
    orbitForm->addRow("Mean Anomaly:", m_meanAnomalySpin);

    mainLayout->addWidget(orbitGroup);

    //live preview stuff
    auto* previewGroup = new QGroupBox("Orbit Preview", this);
    auto* previewForm = new QFormLayout(previewGroup);

    m_parentRadiusLabel = new QLabel("-", this);
    m_periapsisLabel    = new QLabel("-", this);
    m_apoapsisLabel     = new QLabel("-", this);
    m_periodLabel       = new QLabel("-", this);

    previewForm->addRow("Parent radius:", m_parentRadiusLabel);
    previewForm->addRow("Periapsis alt.:", m_periapsisLabel);
    previewForm->addRow("Apoapsis alt.:", m_apoapsisLabel);
    previewForm->addRow("Orbital period:", m_periodLabel);

    mainLayout->addWidget(previewGroup);

    m_warningLabel = new QLabel(this);
    m_warningLabel->setWordWrap(true);
    m_warningLabel->setStyleSheet("color: #F87171; font-weight: bold;");
    m_warningLabel->setVisible(false);
    mainLayout->addWidget(m_warningLabel);

    m_suborbitalCheck = new QCheckBox("Suborbital flight (launch above surface and crash on impact)", this);
    m_suborbitalCheck->setChecked(false);
    mainLayout->addWidget(m_suborbitalCheck);

    m_focusCameraCheck = new QCheckBox("Focus camera on new spacecraft", this);
    m_focusCameraCheck->setChecked(true);
    mainLayout->addWidget(m_focusCameraCheck);

    //buttons
    auto* buttonBox = new QDialogButtonBox(this);
    auto* addButton = buttonBox->addButton("Add Spacecraft", QDialogButtonBox::AcceptRole);
    addButton->setDefault(true);
    buttonBox->addButton(QDialogButtonBox::Cancel);

    connect(buttonBox, &QDialogButtonBox::accepted, this, &AddSpacecraftDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &AddSpacecraftDialog::reject);
    mainLayout->addWidget(buttonBox);

    //fill parent list + hook up signals
    populateParentBodies();

    connect(m_parentCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &AddSpacecraftDialog::onParentBodyChanged);
    connect(m_semiMajorAxisSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &AddSpacecraftDialog::updateOrbitPreview);
    connect(m_eccentricitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged),
            this, &AddSpacecraftDialog::updateOrbitPreview);
    connect(m_suborbitalCheck, &QCheckBox::toggled,
            this, &AddSpacecraftDialog::onSuborbitalToggled);

    onParentBodyChanged(m_parentCombo->currentIndex());
    m_nameEdit->setFocus();
}

void AddSpacecraftDialog::populateParentBodies() {
    m_parentCombo->clear();
    if (!m_solarSystem) return;

    int defaultIndex = 0;
    int currentIndex = 0;

    for (const auto& objPtr : m_solarSystem->getAllObjects()) {
        ObjectType type = objPtr->getType();
        if (type != ObjectType::Star && type != ObjectType::Planet && type != ObjectType::Moon) {
            continue;
        }

        const auto* body = dynamic_cast<const CelestialBody*>(objPtr.get());
        if (!body) continue;

        QString typeLabel = (type == ObjectType::Star)   ? "Star"
                          : (type == ObjectType::Planet) ? "Planet"
                                                         : "Moon";

        QString label = QString("%1 (%2)").arg(QString::fromStdString(body->getName()), typeLabel);
        m_parentCombo->addItem(label, static_cast<qulonglong>(reinterpret_cast<quintptr>(body)));

        if (body->getId() == "planet_earth" || body->getName() == "Earth") {
            defaultIndex = currentIndex;
        }
        ++currentIndex;
    }

    if (m_parentCombo->count() > 0) {
        m_parentCombo->setCurrentIndex(defaultIndex);
    }
}

const CelestialBody* AddSpacecraftDialog::selectedParentBody() const {
    if (m_parentCombo->currentIndex() < 0) return nullptr;
    auto ptrVal = m_parentCombo->currentData().toULongLong();
    return reinterpret_cast<const CelestialBody*>(static_cast<quintptr>(ptrVal));
}

void AddSpacecraftDialog::onParentBodyChanged(int /*index*/) {
    const CelestialBody* body = selectedParentBody();
    if (!body) {
        updateOrbitPreview();
        return;
    }

    double radiusKm = body->getRadius() / 1000.0;
    double defaultSmaKm = (body->getType() == ObjectType::Star)
        ? 1.495978707e8 //1 au
        : radiusKm * 1.15;
    double defaultEcc = 0.0010;

    if (m_suborbitalCheck->isChecked()) {
        //suborbital default (peri 0.5R, apo 1.25R)
        defaultSmaKm = radiusKm * 0.875;
        defaultEcc = 0.4286;
    }

    m_semiMajorAxisSpin->blockSignals(true);
    m_eccentricitySpin->blockSignals(true);
    m_semiMajorAxisSpin->setValue(defaultSmaKm);
    m_semiMajorAxisSpin->setSingleStep(std::max(1.0, std::pow(10.0, std::floor(std::log10(defaultSmaKm)) - 2.0)));
    m_eccentricitySpin->setValue(defaultEcc);
    m_semiMajorAxisSpin->blockSignals(false);
    m_eccentricitySpin->blockSignals(false);

    updateOrbitPreview();
}

void AddSpacecraftDialog::onSuborbitalToggled(bool checked) {
    m_meanAnomalySpin->setEnabled(!checked);

    const CelestialBody* body = selectedParentBody();
    if (checked && body) {
        const double a = m_semiMajorAxisSpin->value() * 1000.0;
        const double e = m_eccentricitySpin->value();
        const double r = body->getRadius();
        const double periapsisAlt = a * (1.0 - e) - r;
        const double apoapsisAlt  = a * (1.0 + e) - r;

        //only overwrite if not already suborbital
        if (periapsisAlt > 0.0 || apoapsisAlt <= 0.0) {
            const double radiusKm = r / 1000.0;
            m_semiMajorAxisSpin->blockSignals(true);
            m_eccentricitySpin->blockSignals(true);
            m_semiMajorAxisSpin->setValue(radiusKm * 0.875);
            m_semiMajorAxisSpin->setSingleStep(std::max(1.0, std::pow(10.0, std::floor(std::log10(radiusKm * 0.875)) - 2.0)));
            m_eccentricitySpin->setValue(0.4286);
            m_semiMajorAxisSpin->blockSignals(false);
            m_eccentricitySpin->blockSignals(false);
        }
    }

    updateOrbitPreview();
}

void AddSpacecraftDialog::updateOrbitPreview() {
    const CelestialBody* body = selectedParentBody();
    if (!body) {
        m_parentRadiusLabel->setText("-");
        m_periapsisLabel->setText("-");
        m_apoapsisLabel->setText("-");
        m_periodLabel->setText("-");
        m_warningLabel->setVisible(false);
        return;
    }

    const double a = m_semiMajorAxisSpin->value() * 1000.0; //m
    const double e = m_eccentricitySpin->value();
    const double parentRadius = body->getRadius();
    const double periapsisAlt = a * (1.0 - e) - parentRadius;
    const double apoapsisAlt  = a * (1.0 + e) - parentRadius;

    const double mu = body->getGravitationalParameter();
    const double periodSec = (mu > 0.0)
        ? 2.0 * std::numbers::pi * std::sqrt(std::pow(a, 3) / mu)
        : 0.0;

    m_parentRadiusLabel->setText(formatDistanceKm(parentRadius));
    m_periapsisLabel->setText(formatDistanceKm(periapsisAlt));
    m_apoapsisLabel->setText(formatDistanceKm(apoapsisAlt));
    m_periodLabel->setText(formatDuration(periodSec));

    if (m_suborbitalCheck->isChecked()) {
        if (apoapsisAlt <= 0.0) {
            m_periapsisLabel->setStyleSheet("color: #F87171; font-weight: bold;");
            m_warningLabel->setStyleSheet("color: #F87171; font-weight: bold;");
            m_warningLabel->setText("Warning: Apoapsis must be above the parent body's surface for a suborbital flight.");
            m_warningLabel->setVisible(true);
        } else if (periapsisAlt <= 0.0) {
            m_periapsisLabel->setStyleSheet("color: #38BDF8; font-weight: bold;");
            m_warningLabel->setStyleSheet("color: #38BDF8; font-weight: bold;");
            m_warningLabel->setText("Suborbital flight ready: launches above surface and crashes upon impact.");
            m_warningLabel->setVisible(true);
        } else {
            m_periapsisLabel->setStyleSheet("");
            m_warningLabel->setStyleSheet("color: #FBBF24; font-weight: bold;");
            m_warningLabel->setText("Note: Periapsis is above the surface, so this trajectory will stay in orbit.");
            m_warningLabel->setVisible(true);
        }
    } else if (periapsisAlt <= 0.0) {
        m_periapsisLabel->setStyleSheet("color: #F87171; font-weight: bold;");
        m_warningLabel->setStyleSheet("color: #F87171; font-weight: bold;");
        m_warningLabel->setText("Warning: Periapsis is at or below the parent body's surface.");
        m_warningLabel->setVisible(true);
    } else if (body->getSoiRadius() > 0.0 && a * (1.0 + e) > body->getSoiRadius()) {
        m_periapsisLabel->setStyleSheet("");
        m_warningLabel->setStyleSheet("color: #FBBF24; font-weight: bold;");
        m_warningLabel->setText("Note: Apoapsis extends beyond the parent body's sphere of influence.");
        m_warningLabel->setVisible(true);
    } else {
        m_periapsisLabel->setStyleSheet("");
        m_warningLabel->setVisible(false);
    }
}

void AddSpacecraftDialog::accept() {
    if (m_nameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Invalid input", "Please enter a name for the spacecraft.");
        m_nameEdit->setFocus();
        return;
    }

    if (!selectedParentBody()) {
        QMessageBox::warning(this, "Invalid input", "Please select a valid parent celestial body.");
        return;
    }

    if (m_dryMassSpin->value() <= 0.0) {
        QMessageBox::warning(this, "Invalid input", "Dry mass must be greater than zero.");
        m_dryMassSpin->setFocus();
        return;
    }

    if (m_semiMajorAxisSpin->value() <= 0.0) {
        QMessageBox::warning(this, "Invalid input", "Semi-major axis must be greater than zero.");
        m_semiMajorAxisSpin->setFocus();
        return;
    }

    const CelestialBody* body = selectedParentBody();
    const double a = m_semiMajorAxisSpin->value() * 1000.0;
    const double e = m_eccentricitySpin->value();
    const double r = body->getRadius();
    const double periapsisAlt = a * (1.0 - e) - r;
    const double apoapsisAlt  = a * (1.0 + e) - r;

    if (m_suborbitalCheck->isChecked()) {
        if (apoapsisAlt <= 0.0) {
            QMessageBox::warning(
                this,
                "Invalid suborbital trajectory",
                "Apoapsis must be above the parent body's surface for a suborbital flight."
            );
            return;
        }
    } else if (periapsisAlt <= 0.0) {
        auto reply = QMessageBox::question(
            this,
            "Sub-Orbital Trajectory",
            "The periapsis is at or below the parent body's surface.\n"
            "Do you still want to add this spacecraft?\n\n"
            "Tip: Enable 'Suborbital flight' to simulate launch above the surface and crash on impact.",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        if (reply != QMessageBox::Yes) {
            return;
        }
    }

    QDialog::accept();
}

std::string AddSpacecraftDialog::generateUniqueId(const std::string& name) const {
    QString slug = QString::fromStdString(name).toLower().trimmed();
    slug.replace(QRegularExpression("[^a-z0-9]+"), "_");
    slug.replace(QRegularExpression("^_+|_+$"), "");
    if (slug.isEmpty()) {
        slug = "custom";
    }

    std::string baseId = "vessel_" + slug.toStdString();
    if (!m_solarSystem || !m_solarSystem->findObjectById(baseId)) {
        return baseId;
    }

    int suffix = 2;
    while (m_solarSystem->findObjectById(baseId + "_" + std::to_string(suffix))) {
        ++suffix;
    }
    return baseId + "_" + std::to_string(suffix);
}

std::unique_ptr<Spacecraft> AddSpacecraftDialog::createSpacecraft() const {
    const CelestialBody* parent = selectedParentBody();
    if (!parent) return nullptr;

    constexpr double degToRad = std::numbers::pi / 180.0;

    std::string name = m_nameEdit->text().trimmed().toStdString();
    std::string mission = m_missionEdit->text().trimmed().toStdString();
    if (mission.empty()) {
        mission = "Custom Mission";
    }
    std::string id = generateUniqueId(name);

    double meanAnomalyRad = m_meanAnomalySpin->value() * degToRad;
    const double a = m_semiMajorAxisSpin->value() * 1000.0;
    const double e = m_eccentricitySpin->value();
    const double r = parent->getRadius();

    if (m_suborbitalCheck->isChecked() && e > 0.0 && a * (1.0 - e) < r && a * (1.0 + e) > r) {
        //find E at surface crossing, start a bit past it going up
        const double cosEImpact = std::clamp((1.0 - r / a) / e, -1.0, 1.0);
        const double eImpact = std::acos(cosEImpact);
        const double eStart = eImpact + 0.02 * (std::numbers::pi - eImpact);
        const double mStart = eStart - e * std::sin(eStart);

        const double mu = parent->getGravitationalParameter();
        if (mu > 0.0) {
            const double period = 2.0 * std::numbers::pi * std::sqrt(std::pow(a, 3) / mu);
            const double n = (2.0 * std::numbers::pi) / period;
            const double simTime = m_solarSystem ? m_solarSystem->getSimulationTime() : 0.0;
            meanAnomalyRad = mStart - n * simTime;
        }
    }

    auto orbit = std::make_unique<Orbit>(
        parent,
        a,
        e,
        m_inclinationSpin->value() * degToRad,
        m_lanSpin->value() * degToRad,
        m_argPeriapsisSpin->value() * degToRad,
        meanAnomalyRad
    );

    auto status = static_cast<VesselStatus>(m_statusCombo->currentData().toInt());

    return std::make_unique<Spacecraft>(
        std::move(id),
        std::move(name),
        std::move(mission),
        m_dryMassSpin->value(),
        m_fuelMassSpin->value(),
        std::move(orbit),
        status
    );
}

bool AddSpacecraftDialog::shouldFocusCamera() const {
    return m_focusCameraCheck->isChecked();
}

QString AddSpacecraftDialog::formatDistanceKm(double meters) const {
    double absM = std::abs(meters);
    if (absM >= 1.496e10) {
        return QString::number(meters / 1.495978707e11, 'f', 3) + " AU";
    }
    return QString::number(meters / 1000.0, 'f', 1) + " km";
}

QString AddSpacecraftDialog::formatDuration(double seconds) const {
    if (seconds < 3600.0) {
        return QString::number(seconds / 60.0, 'f', 1) + " min";
    } else if (seconds < 86400.0 * 2.0) {
        return QString::number(seconds / 3600.0, 'f', 2) + " hrs";
    } else if (seconds < 86400.0 * 365.25) {
        return QString::number(seconds / 86400.0, 'f', 1) + " days";
    }
    return QString::number(seconds / (86400.0 * 365.25), 'f', 2) + " yrs";
}
