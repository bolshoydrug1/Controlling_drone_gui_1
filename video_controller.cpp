#include "video_controller.h"

#include <QCamera>
#include <QCameraDevice>
#include <QMediaCaptureSession>
#include <QVideoSink>
#include <QDebug>

VideoController::VideoController(QObject *parent)
    : QObject(parent)
    , m_captureSession(new QMediaCaptureSession(this))
{
    connect(&m_devices, &QMediaDevices::videoInputsChanged,
            this, &VideoController::onMediaDevicesChanged);
}

VideoController::~VideoController()
{
    stopInternal(false);
}

void VideoController::setVideoSink(QVideoSink *sink)
{
    m_videoSink = sink;
}

QList<QCameraDevice> VideoController::devices() const
{
    return QMediaDevices::videoInputs();
}

QByteArray VideoController::currentDeviceId() const
{
    return m_camera ? m_camera->cameraDevice().id() : QByteArray();
}

QString VideoController::currentDeviceName() const
{
    return m_camera ? m_camera->cameraDevice().description() : QString();
}

void VideoController::start(const QByteArray &deviceId)
{
    // Заменяем предыдущий поток тихо — без «остановлен» в лог
    stopInternal(false);

    QCameraDevice selected;
    const QList<QCameraDevice> inputs = QMediaDevices::videoInputs();
    for (const QCameraDevice &d : inputs) {
        if (d.id() == deviceId) {
            selected = d;
            break;
        }
    }

    if (selected.isNull()) {
        emit errorOccurred(tr("Видеоустройство не найдено"));
        return;
    }

    m_camera = new QCamera(selected, this);
    connect(m_camera, &QCamera::errorOccurred, this,
            [this](QCamera::Error error, const QString &errorString) {
                if (error == QCamera::NoError)
                    return;

                // Сырую строку бэкенда в UI не показываем: на Windows она
                // приходит в локальной кодировке и выглядит как «������».
                qWarning() << "QCamera error:" << errorString;

                // Если устройство всё ещё в системе — это настоящая ошибка.
                const QByteArray active =
                    m_camera ? m_camera->cameraDevice().id() : QByteArray();
                for (const QCameraDevice &d : QMediaDevices::videoInputs()) {
                    if (d.id() == active) {
                        emit errorOccurred(tr("Ошибка видеозахвата"));
                        return;
                    }
                }
                // Иначе — это отключение, его обработает onMediaDevicesChanged().
            });

    m_captureSession->setCamera(m_camera);
    if (m_videoSink)
        m_captureSession->setVideoSink(m_videoSink);

    m_camera->start();
    emit started();
}

void VideoController::stop()
{
    stopInternal(true);
}

void VideoController::stopInternal(bool notify)
{
    if (!m_camera)
        return;

    m_camera->stop();
    m_captureSession->setCamera(nullptr);
    m_camera->deleteLater();
    m_camera = nullptr;

    if (notify)
        emit stopped();
}

void VideoController::onMediaDevicesChanged()
{
    emit devicesChanged();

    if (!m_camera)
        return;

    const QByteArray active = m_camera->cameraDevice().id();
    for (const QCameraDevice &d : QMediaDevices::videoInputs()) {
        if (d.id() == active)
            return; // устройство на месте
    }

    // Активное устройство исчезло из системы — физическое отключение
    const QString name = m_camera->cameraDevice().description();
    stopInternal(false);
    emit deviceLost(name);
}

bool VideoController::isActive() const
{
    return m_camera && m_camera->isActive();
}
