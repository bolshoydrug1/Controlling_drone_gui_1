#ifndef VIDEO_CONTROLLER_H
#define VIDEO_CONTROLLER_H

#include <QObject>
#include <QByteArray>
#include <QList>
#include <QMediaDevices>

class QCamera;
class QCameraDevice;
class QMediaCaptureSession;
class QVideoSink;

/**
 * @brief Управляет видеозахватом с USB/UVC-камеры.
 *
 * Слой между GUI и Qt Multimedia:
 *  - перечисляет камеры (QMediaDevices::videoInputs);
 *  - стартует/останавливает захват (QCamera + QMediaCaptureSession);
 *  - отдаёт кадры в QVideoSink (его ставит QVideoWidget).
 *
 * Кадры не обрабатывает — для будущего компьютерного зрения подключаться
 * к QVideoSink::videoFrameChanged напрямую.
 */
class VideoController : public QObject
{
    Q_OBJECT

public:
    explicit VideoController(QObject *parent = nullptr);
    ~VideoController() override;

    /// Sink, в который QMediaCaptureSession будет складывать кадры.
    /// Обычно это m_videoWidget->videoSink().
    void setVideoSink(QVideoSink *sink);
    QVideoSink *videoSink() const { return m_videoSink; }

    /// Список всех видеокамер, которые сейчас видит система.
    QList<QCameraDevice> devices() const;

    QByteArray currentDeviceId() const;
    QString currentDeviceName() const;

    /// Запустить захват с устройства deviceId (предыдущий закрывается тихо).
    void start(const QByteArray &deviceId);
    void stop();
    bool isActive() const;

signals:
    /// Набор камер изменился (воткнули/вынули устройство).
    void devicesChanged();
    void started();
    void stopped();
    /// Устройство физически отключено (выдернули из USB).
    void deviceLost(const QString &name);
    /// Ошибка захвата. Сырая строка бэкенда сюда не попадает —
    /// она на Windows бывает в неверной кодировке.
    void errorOccurred(const QString &message);

private slots:
    void onMediaDevicesChanged();

private:
    void stopInternal(bool notify);

    QMediaDevices m_devices;                        ///< нужен для сигнала videoInputsChanged
    QMediaCaptureSession *m_captureSession = nullptr;
    QCamera *m_camera = nullptr;
    QVideoSink *m_videoSink = nullptr;              ///< не владеем (принадлежит QVideoWidget)
};

#endif // VIDEO_CONTROLLER_H
