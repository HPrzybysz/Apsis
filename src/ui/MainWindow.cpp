//
// Created by Loter on 17/12/2026.
//

#include "MainWindow.h"
#include "AddSpacecraftDialog.h"
#include "../core/Debris.h"
#include "../core/Spacecraft.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QFileDialog>
#include <QMessageBox>
#include <QWidget>
#include <QVariant>

//allow storing SpaceObject* inside QTreeWidgetItem user data
Q_DECLARE_METATYPE(const SpaceObject*)

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      m_solarSystem(std::make_unique<SolarSystem>())
{
    setWindowTitle("Apsis — 3D Orbital Tracking");
    resize(1600, 900);

    //load real solar system by default
    m_solarSystem->loadRealSolarSystem();

    setupUiLayout();
    rebuildObjectTree();

    //start simulation (~30 FPS)
    m_simTimer = new QTimer(this);
    connect(m_simTimer, &QTimer::timeout, this, &MainWindow::onSimulationTick);
    m_simTimer->start(33);
}

void MainWindow::setupUiLayout() {
    auto* centralWidget = new QWidget(this);
    auto* rootLayout = new QVBoxLayout(centralWidget);
    rootLayout->setContentsMargins(6, 6, 6, 6);
    rootLayout->setSpacing(6);

    // ==========================================
    // TOP CONTROL & TIME-WARP BAR
    // ==========================================
    auto* topBarWidget = new QWidget(this);
    topBarWidget->setMaximumHeight(44);
    auto* topBar = new QHBoxLayout(topBarWidget);
    topBar->setContentsMargins(4, 2, 4, 2);

    auto* loadJsonBtn      = new QPushButton("Import custom system...", this);
    auto* resetBtn         = new QPushButton("Real Solar System", this);
    auto* addSpacecraftBtn = new QPushButton("Add Spacecraft...", this);
    connect(loadJsonBtn,      &QPushButton::clicked, this, &MainWindow::onLoadJsonClicked);
    connect(resetBtn,         &QPushButton::clicked, this, &MainWindow::onResetSolarSystemClicked);
    connect(addSpacecraftBtn, &QPushButton::clicked, this, &MainWindow::onAddSpacecraftClicked);

    topBar->addWidget(loadJsonBtn);
    topBar->addWidget(resetBtn);
    topBar->addWidget(addSpacecraftBtn);
    topBar->addSpacing(15);

    //simulation speed controls
    m_pauseBtn = new QPushButton("Pause", this);
    m_pauseBtn->setCheckable(true);
    connect(m_pauseBtn, &QPushButton::toggled, this, [this](bool paused) {
        m_solarSystem->setPaused(paused);
        m_pauseBtn->setText(paused ? "Resume" : "Pause");
    });
    topBar->addWidget(m_pauseBtn);

    auto addWarpButton = [&](const QString& label, double multiplier) {
        auto* btn = new QPushButton(label, this);
        btn->setMaximumWidth(75);
        connect(btn, &QPushButton::clicked, this, [this, multiplier]() {
            setWarpRate(multiplier);
        });
        topBar->addWidget(btn);
    };

    addWarpButton("1x", 1.0);
    addWarpButton("1,000x", 1000.0);
    addWarpButton("100kx", 100000.0);
    addWarpButton("1Mx", 1000000.0);
    addWarpButton("10Mx", 10000000.0);

    m_warpStatusLabel = new QLabel("Warp: 1x", this);
    m_warpStatusLabel->setStyleSheet("font-weight: bold; color: #38BDF8;");
    topBar->addWidget(m_warpStatusLabel);

    topBar->addStretch();

    //debris fiter
    m_showDebrisCheck = new QCheckBox("Show Debris", this);
    m_showDebrisCheck->setChecked(true);
    connect(m_showDebrisCheck, &QCheckBox::toggled, this, &MainWindow::onToggleDebris);
    topBar->addWidget(m_showDebrisCheck);

    topBar->addSpacing(15);

    m_simClockLabel = new QLabel("MET: 0d 00:00:00", this);
    m_simClockLabel->setStyleSheet("font-family: monospace; font-weight: bold;");
    topBar->addWidget(m_simClockLabel);

    rootLayout->addWidget(topBarWidget, 0); //fixed compact top bar

    // ==========================================
    // MAIN TRACKING STATION WORKSPACE
    // ==========================================
    auto* splitter = new QSplitter(Qt::Horizontal, this);

    // Left: hierarchical object tree
    m_objectTree = new QTreeWidget(this);
    m_objectTree->setHeaderLabel("Tracked Objects (Double-Click to Focus)");
    m_objectTree->setMinimumWidth(220);
    m_objectTree->setMaximumWidth(270);
    connect(m_objectTree, &QTreeWidget::itemClicked, this, &MainWindow::onTreeItemClicked);
    connect(m_objectTree, &QTreeWidget::itemDoubleClicked, this, &MainWindow::onTreeItemDoubleClicked);

    //center: 3D OpenGL viewport
    m_viewport3D = new TrackingViewport3D(m_solarSystem.get(), this);

    //right: telemetry sidebar
    m_telemetryPanel = new TelemetryPanel(this);

    splitter->addWidget(m_objectTree);
    splitter->addWidget(m_viewport3D);
    splitter->addWidget(m_telemetryPanel);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1); // 3D viewport claims all extra horizontal width
    splitter->setStretchFactor(2, 0);

    rootLayout->addWidget(splitter, 1); // fills entire remaining screen height
    setCentralWidget(centralWidget);
}

void MainWindow::rebuildObjectTree(const SpaceObject* selectObject, bool focusSelected) {
    m_objectTree->clear();

    CelestialBody* star = m_solarSystem->getCentralStar();
    if (!star) return;

    auto* starItem = new QTreeWidgetItem(m_objectTree);
    starItem->setText(0, QString::fromStdString(star->getName()));
    starItem->setData(0, Qt::UserRole, static_cast<qulonglong>(reinterpret_cast<quintptr>(star)));

    addTreeChildren(starItem, star);
    m_objectTree->expandAll();

    const SpaceObject* targetSelection = selectObject ? selectObject : star;
    if (QTreeWidgetItem* item = findTreeItem(starItem, targetSelection)) {
        m_objectTree->setCurrentItem(item);
        m_objectTree->scrollToItem(item);
    }

    if (!selectObject || focusSelected) {
        m_viewport3D->setFocusTarget(targetSelection);
    } else if (!m_viewport3D->getFocusTarget()) {
        m_viewport3D->setFocusTarget(star);
    }

    m_viewport3D->setSelectedObject(targetSelection);
    m_telemetryPanel->setTargetObject(targetSelection);
}

QTreeWidgetItem* MainWindow::findTreeItem(QTreeWidgetItem* root, const SpaceObject* obj) const {
    if (!root || !obj) return nullptr;
    auto ptrVal = root->data(0, Qt::UserRole).toULongLong();
    if (reinterpret_cast<const SpaceObject*>(static_cast<quintptr>(ptrVal)) == obj) {
        return root;
    }
    for (int i = 0; i < root->childCount(); ++i) {
        if (QTreeWidgetItem* found = findTreeItem(root->child(i), obj)) {
            return found;
        }
    }
    return nullptr;
}

void MainWindow::addTreeChildren(QTreeWidgetItem* parentItem, const CelestialBody* body) {
    for (const SpaceObject* sat : body->getSatellites()) {
        auto* childItem = new QTreeWidgetItem(parentItem);

        QString prefix;
        if (sat->getType() == ObjectType::Spacecraft) {
            const auto* ship = dynamic_cast<const Spacecraft*>(sat);
            const bool crashed = ship && ship->getStatus() == VesselStatus::Crashed;
            prefix = crashed ? "[Crashed] " : "[Vessel] ";
            if (crashed) {
                childItem->setForeground(0, QColor("#F87171"));
            }
        } else if (sat->getType() == ObjectType::Debris) {
            prefix = "[Debris] ";
        }

        childItem->setText(0, prefix + QString::fromStdString(sat->getName()));
        childItem->setData(0, Qt::UserRole, static_cast<qulonglong>(reinterpret_cast<quintptr>(sat)));

        //recursively add moons and vessels orbiting planets
        if (sat->getType() == ObjectType::Planet || sat->getType() == ObjectType::Moon) {
            addTreeChildren(childItem, dynamic_cast<const CelestialBody*>(sat));
        }
    }
}

void MainWindow::refreshTreeLabels(QTreeWidgetItem* item) {
    if (!item) return;

    auto ptrVal = item->data(0, Qt::UserRole).toULongLong();
    const auto* obj = reinterpret_cast<const SpaceObject*>(static_cast<quintptr>(ptrVal));
    if (obj && obj->getType() == ObjectType::Spacecraft) {
        const auto* ship = dynamic_cast<const Spacecraft*>(obj);
        const bool crashed = ship && ship->getStatus() == VesselStatus::Crashed;
        QString expectedText = (crashed ? "[Crashed] " : "[Vessel] ") + QString::fromStdString(obj->getName());
        if (item->text(0) != expectedText) {
            item->setText(0, expectedText);
            if (crashed) {
                item->setForeground(0, QColor("#F87171"));
            } else {
                item->setData(0, Qt::ForegroundRole, QVariant());
            }
        }
    }

    for (int i = 0; i < item->childCount(); ++i) {
        refreshTreeLabels(item->child(i));
    }
}

void MainWindow::setWarpRate(double multiplier) {
    if (m_solarSystem->isPaused()) {
        m_pauseBtn->setChecked(false);
    }
    m_solarSystem->setTimeWarp(multiplier);
    m_warpStatusLabel->setText(QString("Warp: %1x").arg(multiplier, 0, 'f', 0));
}

void MainWindow::onSimulationTick() {
    //progress the simulation by 33ms * warp multiplier
    m_solarSystem->step(0.033);

    //update MET clock
    long long totalSec = static_cast<long long>(m_solarSystem->getSimulationTime());
    long long days  = totalSec / 86400;
    long long hours = (totalSec % 86400) / 3600;
    long long mins  = (totalSec % 3600) / 60;
    long long secs  = totalSec % 60;

    m_simClockLabel->setText(QString("MET: %1d %2:%3:%4")
        .arg(days)
        .arg(hours, 2, 10, QChar('0'))
        .arg(mins,  2, 10, QChar('0'))
        .arg(secs,  2, 10, QChar('0')));

    //refresh viewport, telemetry + crashed labels
    for (int i = 0; i < m_objectTree->topLevelItemCount(); ++i) {
        refreshTreeLabels(m_objectTree->topLevelItem(i));
    }
    m_viewport3D->update();
    m_telemetryPanel->refreshTelemetry();
}

void MainWindow::onTreeItemClicked(QTreeWidgetItem* item, int /*column*/) {
    auto ptrVal = item->data(0, Qt::UserRole).toULongLong();
    const auto* obj = reinterpret_cast<const SpaceObject*>(static_cast<quintptr>(ptrVal));
    if (obj) {
        m_viewport3D->setSelectedObject(obj);
        m_telemetryPanel->setTargetObject(obj);
    }
}

void MainWindow::onTreeItemDoubleClicked(QTreeWidgetItem* item, int /*column*/) {
    auto ptrVal = item->data(0, Qt::UserRole).toULongLong();
    const auto* obj = reinterpret_cast<const SpaceObject*>(static_cast<quintptr>(ptrVal));
    if (obj) {
        m_viewport3D->setSelectedObject(obj);
        m_viewport3D->setFocusTarget(obj);
        m_telemetryPanel->setTargetObject(obj);
    }
}

void MainWindow::onLoadJsonClicked() {
    QString fileName = QFileDialog::getOpenFileName(
        this, "Load Planetary System JSON", "", "JSON Files (*.json);;All Files (*)"
    );
    if (fileName.isEmpty()) return;

    std::string errorMsg;
    if (m_solarSystem->loadFromJsonFile(fileName.toStdString(), &errorMsg)) {
        rebuildObjectTree();
    } else {
        QMessageBox::warning(this, "Failed to load system", QString::fromStdString(errorMsg));
    }
}

void MainWindow::onResetSolarSystemClicked() {
    m_solarSystem->loadRealSolarSystem();
    rebuildObjectTree();
}

void MainWindow::onAddSpacecraftClicked() {
    bool hasCelestialBody = false;
    for (const auto& obj : m_solarSystem->getAllObjects()) {
        ObjectType t = obj->getType();
        if (t == ObjectType::Star || t == ObjectType::Planet || t == ObjectType::Moon) {
            hasCelestialBody = true;
            break;
        }
    }

    if (!hasCelestialBody) {
        QMessageBox::warning(this, "Cannot add spacecraft", "No celestial body is available in the current simulation to orbit.");
        return;
    }

    AddSpacecraftDialog dialog(m_solarSystem.get(), this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    try {
        std::unique_ptr<Spacecraft> spacecraft = dialog.createSpacecraft();
        if (!spacecraft) return;

        SpaceObject* added = m_solarSystem->addObject(std::move(spacecraft));
        rebuildObjectTree(added, dialog.shouldFocusCamera());
    } catch (const std::exception& ex) {
        QMessageBox::warning(this, "Failed to add spacecraft", QString::fromUtf8(ex.what()));
    }
}

void MainWindow::onToggleDebris(bool checked) {
    for (const auto& obj : m_solarSystem->getAllObjects()) {
        if (obj->getType() == ObjectType::Debris) {
            dynamic_cast<Debris*>(obj.get())->setVisibleInMap(checked);
        }
    }
    m_viewport3D->update();
}
