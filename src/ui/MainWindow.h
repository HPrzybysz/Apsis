//
// Created by Loter on 17/12/2026.
//

#ifndef APSIS_MAINWINDOW_H
#define APSIS_MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QTreeWidget>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <memory>

#include "../simulation/SolarSystem.h"
#include "TrackingViewport3D.h"
#include "TelemetryPanel.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

    std::unique_ptr<SolarSystem> m_solarSystem;
    TrackingViewport3D* m_viewport3D;
    QTreeWidget* m_objectTree;
    TelemetryPanel* m_telemetryPanel;
    QTimer* m_simTimer;

    // Top control bar widgets
    QLabel* m_simClockLabel;
    QLabel* m_warpStatusLabel;
    QPushButton* m_pauseBtn;
    QCheckBox* m_showDebrisCheck;

    void setupUiLayout();
    void rebuildObjectTree(const SpaceObject* selectObject = nullptr, bool focusSelected = false);
    QTreeWidgetItem* findTreeItem(QTreeWidgetItem* root, const SpaceObject* obj) const;
    void addTreeChildren(QTreeWidgetItem* parentItem, const CelestialBody* body);
    void refreshTreeLabels(QTreeWidgetItem* item);
    void setWarpRate(double multiplier);

private slots:
    void onSimulationTick();
    void onTreeItemClicked(QTreeWidgetItem* item, int column);
    void onTreeItemDoubleClicked(QTreeWidgetItem* item, int column);
    void onLoadJsonClicked();
    void onResetSolarSystemClicked();
    void onAddSpacecraftClicked();
    void onToggleDebris(bool checked);

public:
    explicit MainWindow(QWidget* parent = nullptr);
};



#endif //APSIS_MAINWINDOW_H
