//
// Created by Loter on 16/12/2026.
//

#ifndef APSIS_TRACKINGVIEWPORT3D_H
#define APSIS_TRACKINGVIEWPORT3D_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QMatrix4x4>
#include <QPoint>
#include <QColor>
#include <QWidget>

#include "../simulation/SolarSystem.h"

class TrackingViewport3D : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT

    SolarSystem* m_solarSystem;        //sim data
    const SpaceObject* m_focusTarget;  //camera setting to orbit around this object (default star)
    const SpaceObject* m_selectedObject;

    // 3D Spherical Camera Controls
    float m_cameraDistance;            //distance scale (1:1 000 000km)
    float m_cameraYaw;                 //yaw angle (degrees)
    float m_cameraPitch;               //pitch angle (degrees)
    QPoint m_lastMousePos;

    QMatrix4x4 m_projectionMatrix;
    QMatrix4x4 m_viewMatrix;

    // scale factor: 1 OpenGL unit = 10^9 meters (1 million km)
    static constexpr double METERS_TO_UNITS = 1.0e-9;

    //helpers
    void updateCameraMatrices();
    void drawReferenceGrid(const Vector3D& focusWorldPos);
    void drawCelestialBody(const CelestialBody* body, const Vector3D& focusWorldPos);
    void drawOrbitPath(const Orbit* orbit, const QColor& color, const Vector3D& focusWorldPos);
    void drawVesselMarker(const SpaceObject* obj, const Vector3D& focusWorldPos);
    void drawWireSphere(float radius, int slices = 16, int stacks = 12);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    // mouse controls
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

public:
    explicit TrackingViewport3D(SolarSystem* system, QWidget* parent = nullptr);

    void setFocusTarget(const SpaceObject* target);
    void setSelectedObject(const SpaceObject* obj);

signals:
    void objectSelected(const SpaceObject* obj);
};



#endif //APSIS_TRACKINGVIEWPORT3D_H
