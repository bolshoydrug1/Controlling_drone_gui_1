#ifndef F_SELECT_VIDEO_H
#define F_SELECT_VIDEO_H

#include <QWidget>
#include <QByteArray>

namespace Ui {
class F_select_video;
}

/**
 * @brief Окно выбора видеопотока: список USB/UVC-камер.
 *
 * Само ничего не подключает — сообщает выбор сигналом videoDeviceSelected(),
 * а результат подключения ему возвращают через appendLog().
 */
class F_select_video : public QWidget
{
    Q_OBJECT

public:
    explicit F_select_video(QWidget *parent = nullptr);
    ~F_select_video();

    /// Дописывает строку в журнал этого окна.
    void appendLog(const QString &message);

    /// Заново опрашивает систему и перестраивает список камер.
    void refreshDevices();

signals:
    /// Выбрано устройство (его id из QCameraDevice::id()).
    void videoDeviceSelected(const QByteArray &deviceId, const QString &name);

private slots:
    void onConnectClicked();

private:
    Ui::F_select_video *ui;
};

#endif // F_SELECT_VIDEO_H
