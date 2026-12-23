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
      m_cameraDistance(120.0f),
      m_cameraYaw(45.0f),
      m_cameraPitch(28.0f)
{
    QSurfaceFormat format;
    format.setDepthBufferSize(24);
    format.setSamples(4);
    format.setProfile(QSurfaceFormat::CompatibilityProfile);
    setFormat(format);

    if (m_solarSystem) {
        m_focusTarget = m_solarSystem->getCentralStar();
    }
}

void TrackingViewport3D::initializeGL() {
    initializeOpenGLFunctions();

    glClearColor(0.04f, 0.05f, 0.08f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_NORMALIZE);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    GLfloat ambientLight[]  = { 0.45f, 0.45f, 0.48f, 1.0f };
    GLfloat diffuseLight[]  = { 0.75f, 0.75f, 0.75f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
}

void TrackingViewport3D::resizeGL(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    updateCameraMatrices();
}

void TrackingViewport3D::updateCameraMatrices() {
    float aspect = static_cast<float>(width()) / static_cast<float>(std::max(1, height()));

    //dynamic near/far clipping planes dependent on m_cameraDistance
    //keeps far/near ratio sharp zoom levels
    float nearPlane = std::max(m_cameraDistance * 0.0002f, 1.0e-8f);
    float farPlane  = std::max(m_cameraDistance * 500.0f, 50.0f);

    m_projectionMatrix.setToIdentity();
    m_projectionMatrix.perspective(45.0f, aspect, nearPlane, farPlane);

    constexpr float degToRad = static_cast<float>(std::numbers::pi) / 180.0f;
    float yawRad = m_cameraYaw * degToRad;
    float pitchRad = m_cameraPitch * degToRad;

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

    Vector3D sunRelPos = m_solarSystem->getCentralStar()
        ? (m_solarSystem->getCentralStar()->getPosition() - focusWorldPos)
        : Vector3D::zero();
    GLfloat lightPos[] = {
        static_cast<float>(sunRelPos.x * METERS_TO_UNITS),
        static_cast<float>(sunRelPos.y * METERS_TO_UNITS) + 20.0f,
        static_cast<float>(sunRelPos.z * METERS_TO_UNITS),
        1.0f
    };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    //check if candidate is parent of target
    auto isParentOrAncestor = [](const SpaceObject* candidate, const SpaceObject* target) -> bool {
        if (!candidate || !target) return false;
        const Orbit* orb = target->getOrbit();
        while (orb) {
            const CelestialBody* parent = orb->getParentBody();
            if (parent == candidate) return true;
            orb = parent ? parent->getOrbit() : nullptr;
        }
        return false;
    };

    auto isCrashedSpacecraft = [](const SpaceObject* obj) -> bool {
        if (!obj || obj->getType() != ObjectType::Spacecraft) return false;
        const auto* ship = dynamic_cast<const Spacecraft*>(obj);
        return ship && ship->getStatus() == VesselStatus::Crashed;
    };

    const SpaceObject* focusBody = nullptr;
    if (m_focusTarget) {
        if (m_focusTarget->getType() == ObjectType::Star ||
            m_focusTarget->getType() == ObjectType::Planet ||
            m_focusTarget->getType() == ObjectType::Moon) {
            focusBody = m_focusTarget;
        } else if (const Orbit* focusOrbit = m_focusTarget->getOrbit()) {
            focusBody = focusOrbit->getParentBody();
        }
    }

    //hide vessels/debris around other bodies unless selected or focused
    auto isLocalObjectVisibleForFocus = [this, focusBody](const SpaceObject* obj) -> bool {
        if (obj->getType() != ObjectType::Spacecraft && obj->getType() != ObjectType::Debris) {
            return true;
        }
        if (obj == m_selectedObject || obj == m_focusTarget) {
            return true;
        }
        if (!focusBody || focusBody->getType() == ObjectType::Star) {
            return true;
        }
        const Orbit* orb = obj->getOrbit();
        return orb && orb->getParentBody() == focusBody;
    };

    //LOD visibility factor
    auto computeLodAlpha = [this, &focusWorldPos, &isParentOrAncestor](const SpaceObject* obj) -> float {
        if (obj == m_selectedObject || obj == m_focusTarget) return 1.0f;
        if (isParentOrAncestor(obj, m_focusTarget) || isParentOrAncestor(obj, m_selectedObject)) return 1.0f;

        const Orbit* orbit = obj->getOrbit();
        if (!orbit) return 1.0f;

        float orbitSceneRadius = static_cast<float>(orbit->getSemiMajorAxis() * METERS_TO_UNITS);
        float alpha = 1.0f;

        if (obj->getType() == ObjectType::Planet) {
            float maxVisibleCamDist = orbitSceneRadius * 60.0f;
            float fadeStartDist     = orbitSceneRadius * 35.0f;

            if (m_cameraDistance > maxVisibleCamDist) return 0.0f;
            if (m_cameraDistance > fadeStartDist) {
                alpha = 1.0f - ((m_cameraDistance - fadeStartDist) / (maxVisibleCamDist - fadeStartDist));
            }

            //fade inner planets when zoomed way out so sun doesnt "consume" them
            if (m_cameraDistance > 15.0f) {
                if (const CelestialBody* sun = m_solarSystem->getCentralStar()) {
                    Vector3D sunRel = (sun->getPosition() - focusWorldPos) * METERS_TO_UNITS;
                    Vector3D objRel = (obj->getPosition() - focusWorldPos) * METERS_TO_UNITS;
                    float sunDistSq = sunRel.magnitudeSquared();
                    float objFocusDist = objRel.magnitude();
                    float sunVisualRadius = computeStarVisualRadius(sun);

                    if (sunDistSq > 1e-12 && objFocusDist > sunVisualRadius * 2.0f) {
                        float proj = objRel.dot(sunRel) / std::sqrt(sunDistSq);
                        float perpDist = std::sqrt(std::max(0.0, objRel.magnitudeSquared() - proj * proj));
                        float mergeRadius = sunVisualRadius * 1.35f;
                        float fadeRadius  = sunVisualRadius * 2.2f;

                        if (perpDist < mergeRadius) return 0.0f;
                        if (perpDist < fadeRadius) {
                            alpha *= static_cast<float>((perpDist - mergeRadius) / (fadeRadius - mergeRadius));
                        }
                    }
                }
            }
            return std::clamp(alpha, 0.0f, 1.0f);
        }

        if (obj->getType() == ObjectType::Moon ||
            obj->getType() == ObjectType::Spacecraft ||
            obj->getType() == ObjectType::Debris) {
            float maxVisibleCamDist = std::max(orbitSceneRadius * 32.0f, 0.08f);
            float fadeStartDist     = std::max(orbitSceneRadius * 16.0f, 0.04f);

            if (m_cameraDistance > maxVisibleCamDist) return 0.0f;
            if (m_cameraDistance > fadeStartDist) {
                return 1.0f - ((m_cameraDistance - fadeStartDist) / (maxVisibleCamDist - fadeStartDist));
            }
        }
        return 1.0f;
    };

    // hides orbit of focused planet, shows when zooming out
    auto shouldHideFocusedPlanetOrbit = [this](const SpaceObject* obj) -> bool {
        if (obj != m_focusTarget || obj->getType() != ObjectType::Planet) return false;
        const Orbit* orb = obj->getOrbit();
        if (!orb) return false;
        float orbitSceneRadius = static_cast<float>(orb->getSemiMajorAxis() * METERS_TO_UNITS);
        //adjust to bring back orbit earlier
        return m_cameraDistance < (orbitSceneRadius * 0.18f);
    };

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    drawReferenceGrid(focusWorldPos);

    for (const auto& objPtr : m_solarSystem->getAllObjects()) {
        const SpaceObject* obj = objPtr.get();

        //hides the focused star, planets own orbit only when zoomed in close
        if (obj == m_focusTarget && obj->getType() == ObjectType::Star) {
            continue;
        }
        if (shouldHideFocusedPlanetOrbit(obj)) {
            continue;
        }

        if (obj->getType() == ObjectType::Debris) {
            const auto* debris = dynamic_cast<const Debris*>(obj);
            if (debris && !debris->isVisibleInMap()) continue;
        }

        if (isCrashedSpacecraft(obj)) continue;
        if (!isLocalObjectVisibleForFocus(obj)) continue;

        float lodAlpha = computeLodAlpha(obj);
        if (lodAlpha <= 0.02f) continue;

        if (const Orbit* orbit = obj->getOrbit()) {
            bool isSelected = (obj == m_selectedObject);
            QColor orbitColor(200, 208, 218, 175); //spacecrafts orbit path color

            if (isSelected) {
                orbitColor = QColor(250, 204, 21, 255); //selected/focused orbit color
            } else if (obj->getType() == ObjectType::Planet || obj->getType() == ObjectType::Moon) {
                const auto* body = dynamic_cast<const CelestialBody*>(obj);
                if (body) {
                    orbitColor = QColor(QString::fromStdString(body->getHexColor()));
                    orbitColor.setAlpha(static_cast<int>(160 * lodAlpha));
                }
            } else if (obj->getType() == ObjectType::Spacecraft) {
                orbitColor = QColor(205, 212, 220, static_cast<int>(185 * lodAlpha));
            } else if (obj->getType() == ObjectType::Debris) {
                orbitColor = QColor(156, 163, 175, static_cast<int>(95 * lodAlpha));
            } else {
                orbitColor.setAlpha(static_cast<int>(180 * lodAlpha));
            }

            drawOrbitPath(orbit, orbitColor, isSelected, focusWorldPos);
        }
    }

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    const CelestialBody* sun = m_solarSystem->getCentralStar();
    const bool useBackgroundSun = (sun && m_focusTarget != sun && m_cameraDistance < 250.0f);

    //draw sun first to prevent clipping (fool around in here if it still overlaps)
    if (useBackgroundSun) {
        glDepthMask(GL_FALSE);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_LIGHTING);
        drawCelestialBody(sun, focusWorldPos);
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);
    }

    for (const auto& objPtr : m_solarSystem->getAllObjects()) {
        const SpaceObject* obj = objPtr.get();

        if (obj->getType() == ObjectType::Star && useBackgroundSun) {
            continue;
        }

        if (obj->getType() == ObjectType::Debris) {
            const auto* debris = dynamic_cast<const Debris*>(obj);
            if (debris && !debris->isVisibleInMap()) continue;
        }

        if (!isLocalObjectVisibleForFocus(obj)) continue;

        float lodAlpha = computeLodAlpha(obj);
        if (lodAlpha <= 0.05f) continue;

        if (obj->getType() == ObjectType::Star ||
            obj->getType() == ObjectType::Planet ||
            obj->getType() == ObjectType::Moon) {
            if (const auto* body = dynamic_cast<const CelestialBody*>(obj)) {
                glEnable(GL_LIGHTING);
                drawCelestialBody(body, focusWorldPos);
            }
            } else {
                glDisable(GL_LIGHTING);
                drawVesselMarker(obj, focusWorldPos);
            }
    }

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    for (const auto& objPtr : m_solarSystem->getAllObjects()) {
        const SpaceObject* obj = objPtr.get();
        bool isActive = (obj == m_focusTarget || obj == m_selectedObject);
        bool isSpacecraft = (obj->getType() == ObjectType::Spacecraft);

        if (!isActive && !isSpacecraft) continue;
        if (obj->getType() == ObjectType::Star) continue;
        if (shouldHideFocusedPlanetOrbit(obj)) continue;
        if (isCrashedSpacecraft(obj)) continue;
        if (!isLocalObjectVisibleForFocus(obj)) continue;

        float lodAlpha = computeLodAlpha(obj);
        if (lodAlpha <= 0.02f && !isActive) continue;

        if (const Orbit* orb = obj->getOrbit()) {
            bool isSelected = (obj == m_selectedObject);
            QColor color = isSelected
                ? QColor(250, 204, 21, 255)
                : QColor(215, 220, 228, static_cast<int>(210 * (isActive ? 1.0f : lodAlpha)));
            drawOrbitPath(orb, color, isSelected, focusWorldPos);
        }
    }
    glEnable(GL_DEPTH_TEST);
}

void TrackingViewport3D::drawReferenceGrid(const Vector3D& focusWorldPos) {
    float offsetX = static_cast<float>(-focusWorldPos.x * METERS_TO_UNITS);
    float offsetY = static_cast<float>(-focusWorldPos.y * METERS_TO_UNITS) - 25.0f;
    float offsetZ = static_cast<float>(-focusWorldPos.z * METERS_TO_UNITS);

    glPushMatrix();
    glTranslatef(offsetX, offsetY, offsetZ);

    glLineWidth(1.0f);
    glColor4f(0.22f, 0.27f, 0.38f, 0.26f);

    constexpr int gridLines = 25;
    constexpr float spacing = 20.0f;
    float extent = gridLines * spacing;

    glBegin(GL_LINES);
    for (int i = -gridLines; i <= gridLines; ++i) {
        float pos = static_cast<float>(i) * spacing;
        glVertex3f(pos, 0.0f, -extent);
        glVertex3f(pos, 0.0f,  extent);

        glVertex3f(-extent, 0.0f, pos);
        glVertex3f( extent, 0.0f, pos);
    }
    glEnd();
    glPopMatrix();
}

void TrackingViewport3D::drawOrbitPath(const Orbit* orbit, const QColor& color, bool isSelected, const Vector3D& focusWorldPos) {
    //orbit path drawing precision
    std::vector<Vector3D> points = orbit->generateOrbitPathPoints(720);

    glLineWidth(isSelected ? 2.4f : 1.4f);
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

float TrackingViewport3D::computeStarVisualRadius(const CelestialBody* star) const {
    if (!star) return 0.001f;

    const float starPhysical = static_cast<float>(star->getRadius() * METERS_TO_UNITS);
    float maxStarRadius = 1.4f;

    for (const SpaceObject* sat : star->getSatellites()) {
        if (const Orbit* satOrbit = sat->getOrbit()) {
            float satPeri = static_cast<float>(satOrbit->getPeriapsis() * METERS_TO_UNITS);
            if (m_cameraDistance < satPeri * 60.0f) {
                maxStarRadius = std::min(maxStarRadius, satPeri * 0.48f);
            }
        }
    }

    float screenAssisted = m_cameraDistance * 0.015f;
    return std::clamp(screenAssisted, starPhysical, std::max(starPhysical, maxStarRadius));
}

void TrackingViewport3D::drawCelestialBody(const CelestialBody* body, const Vector3D& focusWorldPos) {
    Vector3D relPos = body->getPosition() - focusWorldPos;
    float x = static_cast<float>(relPos.x * METERS_TO_UNITS);
    float y = static_cast<float>(relPos.y * METERS_TO_UNITS);
    float z = static_cast<float>(relPos.z * METERS_TO_UNITS);

    float physicalRadius = static_cast<float>(body->getRadius() * METERS_TO_UNITS);
    float renderRadius = physicalRadius;

    const CelestialBody* centralStar = m_solarSystem ? m_solarSystem->getCentralStar() : nullptr;
    float sunVisualRadius = computeStarVisualRadius(centralStar);

    if (body->getType() == ObjectType::Star) {
        renderRadius = computeStarVisualRadius(body);
    } else if (body->getType() == ObjectType::Planet) {
        float earthRefRadius = 6.371e6f;
        float relativeSize = std::cbrt(static_cast<float>(body->getRadius()) / earthRefRadius);
        float screenAssisted = m_cameraDistance * 0.0065f * relativeSize;

        float maxPlanetRadius = sunVisualRadius * 0.62f;

        for (const SpaceObject* sat : body->getSatellites()) {
            if (const Orbit* satOrbit = sat->getOrbit()) {
                float satDist = static_cast<float>(satOrbit->getSemiMajorAxis() * METERS_TO_UNITS);
                if (m_cameraDistance < satDist * 100.0f) {
                    maxPlanetRadius = std::min(maxPlanetRadius, satDist * 0.78f);
                }
            }
        }
        renderRadius = std::clamp(screenAssisted, physicalRadius, std::max(physicalRadius, maxPlanetRadius));
    } else {
        float lunaRefRadius = 1.7374e6f;
        float relativeSize = std::cbrt(static_cast<float>(body->getRadius()) / lunaRefRadius);
        float screenAssisted = m_cameraDistance * 0.0030f * relativeSize;
        float maxMoonRadius = 0.4f;
        if (const Orbit* orb = body->getOrbit()) {
            maxMoonRadius = static_cast<float>(orb->getSemiMajorAxis() * METERS_TO_UNITS) * 0.14f;
        }
        renderRadius = std::clamp(screenAssisted, physicalRadius, std::max(physicalRadius, maxMoonRadius));
    }

    QColor color(QString::fromStdString(body->getHexColor()));

    glPushMatrix();
    glTranslatef(x, y, z);

    constexpr float radToDeg = 180.0f / static_cast<float>(std::numbers::pi);
    glRotatef(static_cast<float>(body->getAxialTilt()) * radToDeg, 0.0f, 0.0f, 1.0f);
    if (m_solarSystem) {
        float spinDeg = static_cast<float>(body->getRotationalAngleAtTime(m_solarSystem->getSimulationTime())) * radToDeg;
        glRotatef(spinDeg, 0.0f, 1.0f, 0.0f);
    }

    if (body->getType() == ObjectType::Star) {
        GLfloat emission[] = { color.redF() * 0.85f, color.greenF() * 0.85f, color.blueF() * 0.6f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, emission);
    } else {
        GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);
    }

    glColor3f(color.redF(), color.greenF(), color.blueF());
    drawSolidSphere(renderRadius, 28, 20);

    GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_EMISSION, noEmission);

    glPopMatrix();
}

void TrackingViewport3D::drawVesselMarker(const SpaceObject* obj, const Vector3D& focusWorldPos) {
    Vector3D relPos = obj->getPosition() - focusWorldPos;
    float x = static_cast<float>(relPos.x * METERS_TO_UNITS);
    float y = static_cast<float>(relPos.y * METERS_TO_UNITS);
    float z = static_cast<float>(relPos.z * METERS_TO_UNITS);

    float s = m_cameraDistance * 0.0055f;
    if (const Orbit* orb = obj->getOrbit()) {
        float orbitRadius = static_cast<float>(orb->getSemiMajorAxis() * METERS_TO_UNITS);
        s = std::min(s, orbitRadius * 0.045f);
    }
    s = std::max(s, 0.000003f);

    if (obj->getType() == ObjectType::Spacecraft) {
        const auto* ship = dynamic_cast<const Spacecraft*>(obj);
        if (ship && ship->getStatus() == VesselStatus::Crashed) {
            glColor3f(0.95f, 0.25f, 0.25f);
        } else {
            glColor3f(0.20f, 0.90f, 0.55f);
        }
    } else {
        glColor3f(0.60f, 0.65f, 0.70f);
    }

    glPushMatrix();
    glTranslatef(x, y, z);
    glLineWidth(1.3f);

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

void TrackingViewport3D::drawSolidSphere(float radius, int slices, int stacks) {
    constexpr float pi = static_cast<float>(std::numbers::pi);

    for (int i = 0; i < stacks; ++i) {
        float phi1 = pi * static_cast<float>(i) / static_cast<float>(stacks);
        float phi2 = pi * static_cast<float>(i + 1) / static_cast<float>(stacks);

        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j <= slices; ++j) {
            float theta = 2.0f * pi * static_cast<float>(j) / static_cast<float>(slices);
            float cosTheta = std::cos(theta);
            float sinTheta = std::sin(theta);

            float nx1 = std::sin(phi1) * cosTheta;
            float ny1 = std::cos(phi1);
            float nz1 = std::sin(phi1) * sinTheta;
            glNormal3f(nx1, ny1, nz1);
            glVertex3f(radius * nx1, radius * ny1, radius * nz1);

            float nx2 = std::sin(phi2) * cosTheta;
            float ny2 = std::cos(phi2);
            float nz2 = std::sin(phi2) * sinTheta;
            glNormal3f(nx2, ny2, nz2);
            glVertex3f(radius * nx2, radius * ny2, radius * nz2);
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
        m_cameraPitch = std::clamp(m_cameraPitch, -89.0f, 89.0f);
        update();
    }
}

void TrackingViewport3D::wheelEvent(QWheelEvent* event) {
    float zoomFactor = (event->angleDelta().y() > 0) ? 0.85f : 1.18f;
    m_cameraDistance = std::clamp(m_cameraDistance * zoomFactor, 0.00002f, 850.0f);
    update();
}

void TrackingViewport3D::setFocusTarget(const SpaceObject* target) {
    if (!target) return;

    m_focusTarget = target;

    if (target->getOrbit()) {
        Vector3D vel = target->getVelocity();
        if (vel.magnitudeSquared() > 0.0) {
            constexpr float radToDeg = 180.0f / static_cast<float>(std::numbers::pi);
            m_cameraYaw = static_cast<float>(std::atan2(vel.x, vel.z)) * radToDeg + 90.0f;
            m_cameraPitch = 22.0f;
        }
    }

    if (target->getType() == ObjectType::Star) {
        const auto* star = dynamic_cast<const CelestialBody*>(target);
        float maxSatOrbit = 0.0f;
        if (star) {
            for (const SpaceObject* sat : star->getSatellites()) {
                if (const Orbit* orb = sat->getOrbit()) {
                    maxSatOrbit = std::max(maxSatOrbit, static_cast<float>(orb->getSemiMajorAxis() * METERS_TO_UNITS));
                }
            }
        }
        m_cameraDistance = (maxSatOrbit > 0.0f) ? (maxSatOrbit * 2.65f) : 120.0f;
    } else if (target->getType() == ObjectType::Planet) {
        const auto* planet = dynamic_cast<const CelestialBody*>(target);
        float maxSatOrbit = 0.0f;
        if (planet) {
            for (const SpaceObject* sat : planet->getSatellites()) {
                if (const Orbit* orb = sat->getOrbit()) {
                    maxSatOrbit = std::max(maxSatOrbit, static_cast<float>(orb->getSemiMajorAxis() * METERS_TO_UNITS));
                }
            }
        }
        m_cameraDistance = (maxSatOrbit > 0.0f) ? (maxSatOrbit * 2.2f) : 0.03f;
    } else if (target->getType() == ObjectType::Moon) {
        const auto* moon = dynamic_cast<const CelestialBody*>(target);
        float moonRadiusUnits = moon ? static_cast<float>(moon->getRadius() * METERS_TO_UNITS) : 0.0001f;
        m_cameraDistance = std::clamp(moonRadiusUnits * 15.0f, 0.00004f, 0.005f);
    } else {

        m_cameraDistance = 0.0006f;
    }
    update();
}

void TrackingViewport3D::setSelectedObject(const SpaceObject* obj) {
    m_selectedObject = obj;
    emit objectSelected(obj);
    update();
}
