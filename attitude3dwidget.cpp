#include "attitude3dwidget.h"

#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>

namespace {
const char *kVertexShader = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
uniform mat4 uMvp;
uniform mat4 uModel;
out vec3 vNormal;
void main() {
    gl_Position = uMvp * vec4(aPos, 1.0);
    vNormal = mat3(uModel) * aNormal;
}
)";

const char *kFragmentShader = R"(
#version 330 core
in vec3 vNormal;
out vec4 fragColor;
void main() {
    vec3 n = normalize(vNormal);
    if (!gl_FrontFacing) n = -n;   // чтобы обе стороны были освещены одинаково
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.6));
    float diff = max(dot(n, lightDir), 0.0);
    float ambient = 0.35;
    vec3 base = vec3(0.24, 0.30, 0.40);
    fragColor = vec4(base * (ambient + diff), 1.0);
}
)";
}

Attitude3DWidget::Attitude3DWidget(QWidget *parent)
    : QOpenGLWidget(parent)
{
}

Attitude3DWidget::~Attitude3DWidget() = default;

void Attitude3DWidget::setAttitude(float rollDeg, float pitchDeg)
{
    m_rollDeg = rollDeg;
    m_pitchDeg = pitchDeg;
    update();
}

void Attitude3DWidget::initializeGL()
{
    initializeOpenGLFunctions();

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.12f, 0.13f, 0.15f, 1.0f);

    m_program = new QOpenGLShaderProgram(this);
    if (!m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, kVertexShader))
        qWarning() << "Vertex shader:" << m_program->log();
    if (!m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, kFragmentShader))
        qWarning() << "Fragment shader:" << m_program->log();
    m_program->link();
    m_program->bind();

    // Камера: сверху-спереди, смотрит на origin
    m_view.setToIdentity();
    m_view.lookAt(QVector3D(0.0f, 0.30f, 0.65f),
                  QVector3D(0.0f, 0.0f, 0.0f),
                  QVector3D(0.0f, 1.0f, 0.0f));

    if (!m_mesh.load(QStringLiteral(":/fpv_models/quadcopter.obj"))) {
        qWarning() << "Модель дрона не загружена";
    }
    m_vertexCount = m_mesh.vertexCount();

    m_vao = new QOpenGLVertexArrayObject(this);
    m_vao->create();
    m_vao->bind();

    m_vbo = new QOpenGLBuffer(QOpenGLBuffer::VertexBuffer);
    m_vbo->create();
    m_vbo->bind();
    m_vbo->allocate(m_mesh.vertices().constData(),
                    m_mesh.vertices().size() * int(sizeof(float)));

    const int stride = 6 * int(sizeof(float));
    m_program->enableAttributeArray(0);
    m_program->setAttributeBuffer(0, GL_FLOAT, 0, 3, stride);
    m_program->enableAttributeArray(1);
    m_program->setAttributeBuffer(1, GL_FLOAT, 3 * int(sizeof(float)), 3, stride);

    m_vao->release();
    m_vbo->release();
    m_program->release();
}

void Attitude3DWidget::resizeGL(int w, int h)
{
    const float aspect = h > 0 ? float(w) / float(h) : 1.0f;
    m_proj.setToIdentity();
    m_proj.perspective(45.0f, aspect, 0.01f, 10.0f);
}

void Attitude3DWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_program->bind();

    QMatrix4x4 model;
    model.rotate(m_rollDeg, 0.0f, 0.0f, 1.0f);   // крен: вокруг оси Z (вперёд)
    model.rotate(m_pitchDeg, 1.0f, 0.0f, 0.0f);  // тангаж: вокруг оси X (вправо)

    m_program->setUniformValue("uMvp", m_proj * m_view * model);
    m_program->setUniformValue("uModel", model);

    m_vao->bind();
    glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
    m_vao->release();

    m_program->release();
}
