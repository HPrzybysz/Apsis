//
// Created by Loter on 20/12/2026.
//

#ifndef APSIS_ADDSPACECRAFTDIALOG_H
#define APSIS_ADDSPACECRAFTDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <memory>
#include <string>

#include "../simulation/SolarSystem.h"

class AddSpacecraftDialog : public QDialog {
    Q_OBJECT

    const SolarSystem* m_solarSystem;

    //vessel fields
    QLineEdit* m_nameEdit;
    QLineEdit* m_missionEdit;
    QDoubleSpinBox* m_dryMassSpin;
    QDoubleSpinBox* m_fuelMassSpin;
    QComboBox* m_statusCombo;

    //orbit params
    QComboBox* m_parentCombo;
    QDoubleSpinBox* m_semiMajorAxisSpin;
    QDoubleSpinBox* m_eccentricitySpin;
    QDoubleSpinBox* m_inclinationSpin;
    QDoubleSpinBox* m_lanSpin;
    QDoubleSpinBox* m_argPeriapsisSpin;
    QDoubleSpinBox* m_meanAnomalySpin;

    //preview labels
    QLabel* m_parentRadiusLabel;
    QLabel* m_periapsisLabel;
    QLabel* m_apoapsisLabel;
    QLabel* m_periodLabel;
    QLabel* m_warningLabel;

    QCheckBox* m_suborbitalCheck;
    QCheckBox* m_focusCameraCheck;

    void populateParentBodies();
    const CelestialBody* selectedParentBody() const;
    std::string generateUniqueId(const std::string& name) const;
    QString formatDistanceKm(double meters) const;
    QString formatDuration(double seconds) const;

private slots:
    void onParentBodyChanged(int index);
    void onSuborbitalToggled(bool checked);
    void updateOrbitPreview();

protected:
    void accept() override;

public:
    explicit AddSpacecraftDialog(const SolarSystem* system, QWidget* parent = nullptr);

    std::unique_ptr<Spacecraft> createSpacecraft() const;
    bool shouldFocusCamera() const;
};

#endif //APSIS_ADDSPACECRAFTDIALOG_H
