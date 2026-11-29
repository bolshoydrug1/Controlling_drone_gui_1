#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QByteArray>
#include <QPointer>
#include <QThread>
#include "joystick_CTRL/joystick_ctrl.h"
#include "f_select_ctrl.h"
#include "f_select_video.h"
#include "video_controller.h"
#include "telemetry_receiver.h"

class QVideoWidget;
class Attitude3DWidget;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onJoystickConnected(const QString &name);
    void onJoystickDisconnected();
    void onJoystickError(const QString &message);
    void onAxisChanged(int axis, int value);
    void onButtonPressed(int button);
    void onCommandReady(const QString &commandType, const QVariantMap &data);

    void on_pb_select_ctrl_clicked();
    void onControllerSelected(int deviceIndex, const QString &name);

    void on_pb_select_video_clicked();
    void onVideoDeviceSelected(const QByteArray &deviceId, const QString &name);

    void on_pb_refresh_com_clicked();
    void on_pb_connect_com_clicked();

    void onTelemetryFrame(TelemetryFrame_t frame);
    void onTelemetryConnected();
    void onTelemetryDisconnected();
    void onTelemetryError(const QString &message);

private:
    /// Чем сейчас управляют: ничего, клавиатура или джойстик.
    enum class ControlSource { None, Keyboard, Joystick };

    void populateComPorts();
    void startTelemetryReceiver(const QString &portName, qint32 baudRate);
    void stopTelemetryReceiver();

    void logMessage(const QString &text);
    void setControllerStatus(const QString &text);
    void setVideoStatus(const QString &text);
    void releaseCurrentController();

    Ui::MainWindow *ui;
    JoystickController *m_joystick = nullptr;
    QPointer<F_select_ctrl> m_selectCtrl;    ///< окно выбора управления (может быть nullptr)
    ControlSource m_controlSource = ControlSource::None;

    VideoController *m_videoController = nullptr;
    QVideoWidget *m_videoWidget = nullptr;
    QPointer<F_select_video> m_selectVideo;  ///< окно выбора видеопотока (может быть nullptr)

    Attitude3DWidget *m_attitudeWidget = nullptr;  ///< 3D-модель ориентации

    QThread *m_telemetryThread = nullptr;
    TelemetryReceiver *m_telemetryReceiver = nullptr;
};
#endif // MAINWINDOW_H
