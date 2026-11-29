#ifndef ATTITUDE3DWIDGET_H
#define ATTITUDE3DWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QMatrix4x4>

#include "mesh.h"

class QOpenGLShaderProgram;
class QOpenGLBuffer;
class QOpenGLVertexArrayObject;

/**
 * @brief Отрисовывает 3D-модель дрона с наклоном по крену и тангажу.
 *
 * Без рыскания (магнетометра нет). Сейчас углы задаются извне (слайдеры),
 * позже — из телеметрии IMU.
 *
 * Конвенция модели (OBJ): +Y вверх, +Z вперёд, +X вправо.
 *   крен   — поворот вокруг продольной оси Z;
 *   тангаж — поворот вокруг поперечной оси X.
 */
class Attitude3DWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit Attitude3DWidget(QWidget *parent = nullptr);
    ~Attitude3DWidget() override;

    /// Углы в градусах. Знак уточняется при отладке слайдерами.
    void setAttitude(float rollDeg, float pitchDeg);

protected:
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int w, int h) override;

private:
    QOpenGLShaderProgram *m_program = nullptr;
    QOpenGLBuffer *m_vbo = nullptr;
    QOpenGLVertexArrayObject *m_vao = nullptr;
    Mesh m_mesh;

    int m_vertexCount = 0;
    float m_rollDeg = 0.0f;
    float m_pitchDeg = 0.0f;

    QMatrix4x4 m_proj;
    QMatrix4x4 m_view;
};

#endif // ATTITUDE3DWIDGET_H
