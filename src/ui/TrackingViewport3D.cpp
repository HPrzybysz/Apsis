//
// Created by Loter on 16/12/2026.
//

#include "TrackingViewport3D.h"

#include "../core/CelestialBody.h"
#include "../core/Spacecraft.h"
#include "../core/Debris.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QSurfaceFormat>
#include <QVector3D>
#include <algorithm>
#include <cmath>
#include <numbers>

TrackingViewport3D::TrackingViewport3D(SolarSystem* system, QWidget* parent)
    : QOpenGLWidget(parent),
      m_solarSystem(system),
      m_focusTarget(nullptr),
      m_selectedObject(nullptr),
      m_cameraDistance(35.0f),
      m_cameraYaw(45.0f),
      m_cameraPitch(30.0f)
{
    // Request OpenGL 2.1 / Compatibility profile so clean immediate-mode lines & wireframes work out of the box
    QSurfaceFormat format;
    format.setDepthBufferSize(24);
    format.setSamples(4); // 4x MSAA anti-aliasing
    format.setProfile(QSurfaceFormat::CompatibilityProfile);
    setFormat(format);

    if (m_solarSystem) {
        m_focusTarget = m_solarSystem->getCentralStar();
    }
}

void TrackingViewport3D::initializeGL() {
    initializeOpenGLFunctions();

    //space background color
    glClearColor(0.04f, 0.05f, 0.08f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
}

void TrackingViewport3D::resizeGL(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);

    m_projectionMatrix.setToIdentity();
    float aspect = static_cast<float>(w) / static_cast<float>(h);
    //zooming in close to moons/stations doesn't clip them
    m_projectionMatrix.perspective(45.0f, aspect, 0.0001f, 5000.0f);
}

void TrackingViewport3D::updateCameraMatrices() {
    constexpr float degToRad = static_cast<float>(std::numbers::pi) / 180.0f;
    float yawRad = m_cameraYaw * degToRad;
    float pitchRad = m_cameraPitch * degToRad;

    // Spherical coordinates around origin (0,0,0), which represents m_focusTarget
    float camX = m_cameraDistance * std::cos(pitchRad) * std::sin(yawRad);
    float camY = m_cameraDistance * std::sin(pitchRad);
    float camZ = m_cameraDistance * std::cos(pitchRad) * std::cos(yawRad);

    m_viewMatrix.setToIdentity();
    m_viewMatrix.lookAt(QVector3D(camX, camY, camZ),
                        QVector3D(0.0f, 0.0f, 0.0f),
                        QVector3D(0.0f, 1.0f, 0.0f));

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(m_projectionMatrix.constData());

    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(m_viewMatrix.constData());
}

void TrackingViewport3D::paintGL() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if (!m_solarSystem) return;

    updateCameraMatrices();

    Vector3D focusWorldPos = m_focusTarget ? m_focusTarget->getPosition() : Vector3D::zero();

    //draw subtle ecliptic reference grid
    drawReferenceGrid(focusWorldPos);

    //render all objects and their orbital paths
    for (const auto& objPtr : m_solarSystem->getAllObjects()) {
        const SpaceObject* obj = objPtr.get();

        //map filter for debris
        if (obj->getType() == ObjectType::Debris) {
            const auto* debris = static_cast<const Debris*>(obj);
            if (!debris->isVisibleInMap()) continue;
        }

        //draw orbit path if object is orbiting something
        if (const Orbit* orbit = obj->getOrbit()) {
            QColor orbitColor(100, 149, 237, 140); //default color
            if (obj == m_selectedObject) {
                orbitColor = QColor(250, 204, 21, 255); //path color when selected
            } else if (obj->getType() == ObjectType::Planet ||
                       obj->getType() == ObjectType::Moon) {
                const auto* body = dynamic_cast<const CelestialBody*>(obj);
                orbitColor = QColor(QString::fromStdString(body->getHexColor()));
                orbitColor.setAlpha(150);
            } else if (obj->getType() == ObjectType::Debris) {
                orbitColor = QColor(156, 163, 175, 90); //path color for debris
            }
            drawOrbitPath(orbit, orbitColor, focusWorldPos);
        }

        //body or spacecraft marker
        if (obj->getType() == ObjectType::Star ||
            obj->getType() == ObjectType::Planet ||
            obj->getType() == ObjectType::Moon) {
            drawCelestialBody(static_cast<const CelestialBody*>(obj), focusWorldPos);
        } else {
            drawVesselMarker(obj, focusWorldPos);
        }
    }
}

void TrackingViewport3D::drawReferenceGrid(const Vector3D& focusWorldPos) {
    float offsetX = static_cast<float>(-focusWorldPos.x * METERS_TO_UNITS);
    float offsetY = static_cast<float>(-focusWorldPos.y * METERS_TO_UNITS);
    float offsetZ = static_cast<float>(-focusWorldPos.z * METERS_TO_UNITS);

    glPushMatrix();
    glTranslatef(offsetX, offsetY, offsetZ);

    glLineWidth(1.0f);
    glColor4f(0.2f, 0.25f, 0.35f, 0.35f);

    constexpr int gridLines = 10;
    constexpr float spacing = 5.0f; // 5 million km per grid square
    float extent = gridLines * spacing;

    glBegin(GL_LINES);
    for (int i = -gridLines; i <= gridLines; ++i) {
        float pos = i * spacing;
        glVertex3f(pos, 0.0f, -extent);
        glVertex3f(pos, 0.0f,  extent);

        glVertex3f(-extent, 0.0f, pos);
        glVertex3f( extent, 0.0f, pos);
    }
    glEnd();
    glPopMatrix();
}

void TrackingViewport3D::drawOrbitPath(const Orbit* orbit, const QColor& color, const Vector3D& focusWorldPos) {
    std::vector<Vector3D> points = orbit->generateOrbitPathPoints(128);

    glLineWidth((orbit->getParentBody() == m_selectedObject) ? 2.0f : 1.3f);
    glColor4f(color.redF(), color.greenF(), color.blueF(), color.alphaF());

    glBegin(GL_LINE_STRIP);
    for (const auto& pt : points) {
        float x = static_cast<float>((pt.x - focusWorldPos.x) * METERS_TO_UNITS);
        float y = static_cast<float>((pt.y - focusWorldPos.y) * METERS_TO_UNITS);
        float z = static_cast<float>((pt.z - focusWorldPos.z) * METERS_TO_UNITS);
        glVertex3f(x, y, z);
    }
    glEnd();
}

void TrackingViewport3D::drawCelestialBody(const CelestialBody* body, const Vector3D& focusWorldPos) {
    Vector3D relPos = body->getPosition() - focusWorldPos;
    float x = static_cast<float>(relPos.x * METERS_TO_UNITS);
    float y = static_cast<float>(relPos.y * METERS_TO_UNITS);
    float z = static_cast<float>(relPos.z * METERS_TO_UNITS);

    // physical radius scaled to scene units, with a tiny minimum visual radius so planets stay visible from afar
    float physicalRadius = static_cast<float>(body->getRadius() * METERS_TO_UNITS);
    float minVisualRadius = (body->getType() == ObjectType::Star) ? 0.45f : (m_cameraDistance * 0.008f);
    float renderRadius = std::max(physicalRadius, minVisualRadius);

    QColor color(QString::fromStdString(body->getHexColor()));
    if (body == m_selectedObject) {
        color = QColor("#FACC15"); // Highlight gold when selected
    }

    glPushMatrix();
    glTranslatef(x, y, z);

    //axial tilt and spin angle
    constexpr float radToDeg = 180.0f / static_cast<float>(std::numbers::pi);
    glRotatef(static_cast<float>(body->getAxialTilt()) * radToDeg, 0.0f, 0.0f, 1.0f);
    if (m_solarSystem) {
        float spinDeg = static_cast<float>(body->getRotationalAngleAtTime(m_solarSystem->getSimulationTime())) * radToDeg;
        glRotatef(spinDeg, 0.0f, 1.0f, 0.0f);
    }

    glColor4f(color.redF(), color.greenF(), color.blueF(), 0.9f);
    glLineWidth(1.0f);
    drawWireSphere(renderRadius, 18, 12);

    glPopMatrix();
}

void TrackingViewport3D::drawVesselMarker(const SpaceObject* obj, const Vector3D& focusWorldPos) {
    Vector3D relPos = obj->getPosition() - focusWorldPos;
    float x = static_cast<float>(relPos.x * METERS_TO_UNITS);
    float y = static_cast<float>(relPos.y * METERS_TO_UNITS);
    float z = static_cast<float>(relPos.z * METERS_TO_UNITS);

    float s = m_cameraDistance * 0.012f;

    if (obj == m_selectedObject) {
        glColor3f(0.98f, 0.80f, 0.08f);
    } else if (obj->getType() == ObjectType::Spacecraft) {
        glColor3f(0.20f, 0.90f, 0.55f);
    } else {
        glColor3f(0.60f, 0.65f, 0.70f);
    }

    glPushMatrix();
    glTranslatef(x, y, z);
    glLineWidth(1.5f);

    //draw a 3D octahedron (diamond) marker
    glBegin(GL_LINE_LOOP);
    glVertex3f( s, 0.0f,  0.0f);
    glVertex3f( 0.0f, 0.0f,  s);
    glVertex3f(-s, 0.0f,  0.0f);
    glVertex3f( 0.0f, 0.0f, -s);
    glEnd();

    glBegin(GL_LINES);
    glVertex3f(0.0f,  s, 0.0f); glVertex3f( s, 0.0f,  0.0f);
    glVertex3f(0.0f,  s, 0.0f); glVertex3f(-s, 0.0f,  0.0f);
    glVertex3f(0.0f,  s, 0.0f); glVertex3f( 0.0f, 0.0f,  s);
    glVertex3f(0.0f,  s, 0.0f); glVertex3f( 0.0f, 0.0f, -s);

    glVertex3f(0.0f, -s, 0.0f); glVertex3f( s, 0.0f,  0.0f);
    glVertex3f(0.0f, -s, 0.0f); glVertex3f(-s, 0.0f,  0.0f);
    glVertex3f(0.0f, -s, 0.0f); glVertex3f( 0.0f, 0.0f,  s);
    glVertex3f(0.0f, -s, 0.0f); glVertex3f( 0.0f, 0.0f, -s);
    glEnd();

    glPopMatrix();
}

void TrackingViewport3D::drawWireSphere(float radius, int slices, int stacks) {
    constexpr float pi = static_cast<float>(std::numbers::pi);

    //lattitude rings
    for (int i = 1; i < stacks; ++i) {
        float phi = pi * static_cast<float>(i) / static_cast<float>(stacks);
        float y = radius * std::cos(phi);
        float r = radius * std::sin(phi);

        glBegin(GL_LINE_LOOP);
        for (int j = 0; j < slices; ++j) {
            float theta = 2.0f * pi * static_cast<float>(j) / static_cast<float>(slices);
            glVertex3f(r * std::cos(theta), y, r * std::sin(theta));
        }
        glEnd();
    }
    //longitude arcs
    for (int j = 0; j < slices; ++j) {
        float theta = 2.0f * pi * static_cast<float>(j) / static_cast<float>(slices);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= stacks; ++i) {
            float phi = pi * static_cast<float>(i) / static_cast<float>(stacks);
            float x = radius * std::sin(phi) * std::cos(theta);
            float y = radius * std::cos(phi);
            float z = radius * std::sin(phi) * std::sin(theta);
            glVertex3f(x, y, z);
        }
        glEnd();
    }
}
void TrackingViewport3D::mousePressEvent(QMouseEvent* event) {
    m_lastMousePos = event->pos();
}
void TrackingViewport3D::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() & (Qt::LeftButton | Qt::RightButton)) {
        QPoint delta = event->pos() - m_lastMousePos;
        m_lastMousePos = event->pos();
        m_cameraYaw   -= delta.x() * 0.4f;
        m_cameraPitch += delta.y() * 0.4f;
        //clamp pitch to avoid gimbal flip at poles
        m_cameraPitch = std::clamp(m_cameraPitch, -89.0f, 89.0f);
        update();
    }
}
void TrackingViewport3D::wheelEvent(QWheelEvent* event) {
    // Multiplicative zoom
    float zoomFactor = (event->angleDelta().y() > 0) ? 0.85f : 1.18f;
    m_cameraDistance = std::clamp(m_cameraDistance * zoomFactor, 0.002f, 500.0f);
    update();
}
void TrackingViewport3D::setFocusTarget(const SpaceObject* target) {
    if (target) {
        m_focusTarget = target;
        //automatically adjust zoom
        if (target->getType() == ObjectType::Star) {
            m_cameraDistance = 35.0f;
        } else if (target->getType() == ObjectType::Planet) {
            m_cameraDistance = 0.15f;
        } else {
            m_cameraDistance = 0.01f;
        }
        update();
    }
}
void TrackingViewport3D::setSelectedObject(const SpaceObject* obj) {
    m_selectedObject = obj;
    emit objectSelected(obj);
    update();
}
