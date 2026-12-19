//
// Created by Loter on 17/12/2026.
//

#ifndef APSIS_TELEMETRYPANEL_H
#define APSIS_TELEMETRYPANEL_H

#include <QWidget>
#include <QLabel>
#include <QGroupBox>
#include "../core/SpaceObject.h"

class TelemetryPanel : public QWidget {
    Q_OBJECT

    const SpaceObject* m_currentObject;

    //basic information
    QLabel* m_nameLabel;
    QLabel* m_typeLabel;
    QLabel* m_parentLabel;

    //orbital and live telemetry
    QLabel* m_altitudeLabel;
    QLabel* m_velocityLabel;
    QLabel* m_apoapsisLabel;
    QLabel* m_periapsisLabel;
    QLabel* m_inclinationLabel;
    QLabel* m_periodLabel;

    //vessel / body specific info
    QGroupBox* m_extraGroupBox;
    QLabel* m_extraInfo1Label;
    QLabel* m_extraInfo2Label;

    QString formatDistance(double meters) const;
    QString formatSpeed(double metersPerSec) const;
    QString formatDuration(double seconds) const;

public:
    explicit TelemetryPanel(QWidget* parent = nullptr);

    void setTargetObject(const SpaceObject* obj);
    void refreshTelemetry();
};


#endif //APSIS_TELEMETRYPANEL_H
