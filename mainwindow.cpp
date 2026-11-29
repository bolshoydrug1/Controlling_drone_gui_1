#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QMessageBox>
#include <QJsonDocument>
#include <QSerialPortInfo>
#include <QTime>
#include <QVideoWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSlider>
#include <QLabel>
#include <QCameraDevice>
#include "f_select_ctrl.h"
#include "attitude3dwidget.h"

namespace {
const QStringList kBaudRates = {"9600", "19200", "38400", "57600", "115200"};
const QString kDefaultBaudRate = "115200";
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_joystick(new JoystickController(this))
{
    ui->setupUi(this);

    qRegisterMetaType<TelemetryFrame_t>("TelemetryFrame_t");

    ui->cb_baud_rate->addItems(kBaudRates);
    ui->cb_baud_rate->setCurrentText(kDefaultBaudRate);
    populateComPorts();

    // Настройка подключения сигналов джойстика
    connect(m_joystick, &JoystickController::connected,
            this, &MainWindow::onJoystickConnected);
    connect(m_joystick, &JoystickController::disconnected,
            this, &MainWindow::onJoystickDisconnected);
    connect(m_joystick, &JoystickController::errorOccurred,
            this, &MainWindow::onJoystickError);
    connect(m_joystick, &JoystickController::axisChanged,
            this, &MainWindow::onAxisChanged);
    connect(m_joystick, &JoystickController::buttonPressed,
            this, &MainWindow::onButtonPressed);
    connect(m_joystick, &JoystickController::commandReady,
            this, &MainWindow::onCommandReady);

    // ---------------------------------------------------------------------
    // Видео
    // ---------------------------------------------------------------------
    m_videoController = new VideoController(this);

    m_videoWidget = new QVideoWidget(ui->gb_video);
    ui->gb_video->layout()->addWidget(m_videoWidget);

    m_videoController->setVideoSink(m_videoWidget->videoSink());

    connect(m_videoController, &VideoController::started, this, [this] {
        const QString name = m_videoController->currentDeviceName();
        setVideoStatus(name);
        logMessage(tr("✅ Видеопоток запущен: %1").arg(name));
        if (m_selectVideo)
            m_selectVideo->appendLog(tr("✅ Подключено: %1").arg(name));
    });
    connect(m_videoController, &VideoController::stopped, this, [this] {
        setVideoStatus(tr("Не выбран"));
        logMessage(tr("⏹ Видеопоток остановлен"));
    });
    connect(m_videoController, &VideoController::errorOccurred, this,
            [this](const QString &message) {
                setVideoStatus(tr("Ошибка"));
                logMessage(tr("❌ Видео: %1").arg(message));
                if (m_selectVideo)
                    m_selectVideo->appendLog(tr("❌ %1").arg(message));
            });
    connect(m_videoController, &VideoController::devicesChanged, this, [this] {
        if (m_selectVideo)
            m_selectVideo->refreshDevices();
    });
    connect(m_videoController, &VideoController::deviceLost, this,
            [this](const QString &name) {
                setVideoStatus(tr("Не выбран"));
                logMessage(tr("🔌 Видеоустройство отключено: %1").arg(name));
                if (m_selectVideo)
                    m_selectVideo->appendLog(tr("🔌 Отключено: %1").arg(name));
            });

    setVideoStatus(tr("Не выбран"));

    // ---------------------------------------------------------------------
    // 3D-модель ориентации (пока управляется слайдерами для отладки осей)
    // ---------------------------------------------------------------------
    m_attitudeWidget = new Attitude3DWidget(ui->gb_3d_model);
    m_attitudeWidget->setMinimumSize(140, 140);
    m_attitudeWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->gb_3d_model->layout()->addWidget(m_attitudeWidget);

    {
        auto *rollSlider = new QSlider(Qt::Horizontal, ui->gb_3d_model);
        rollSlider->setRange(-90, 90);
        auto *pitchSlider = new QSlider(Qt::Horizontal, ui->gb_3d_model);
        pitchSlider->setRange(-90, 90);

        auto *rollRow = new QHBoxLayout();
        auto *rollLabel = new QLabel(tr("Крен: 0°"), ui->gb_3d_model);
        rollRow->addWidget(new QLabel(tr("Крен:"), ui->gb_3d_model));
        rollRow->addWidget(rollSlider);
        rollRow->addWidget(rollLabel);
        ui->gb_3d_model->layout()->addItem(rollRow);

        auto *pitchRow = new QHBoxLayout();
        auto *pitchLabel = new QLabel(tr("Тангаж: 0°"), ui->gb_3d_model);
        pitchRow->addWidget(new QLabel(tr("Тангаж:"), ui->gb_3d_model));
        pitchRow->addWidget(pitchSlider);
        pitchRow->addWidget(pitchLabel);
        ui->gb_3d_model->layout()->addItem(pitchRow);

        const auto apply = [this, rollSlider, pitchSlider, rollLabel, pitchLabel]() {
            const int roll = rollSlider->value();
            const int pitch = pitchSlider->value();
            m_attitudeWidget->setAttitude(roll, pitch);
            rollLabel->setText(tr("Крен: %1°").arg(roll));
            pitchLabel->setText(tr("Тангаж: %1°").arg(pitch));
        };
        connect(rollSlider, &QSlider::valueChanged, this, apply);
        connect(pitchSlider, &QSlider::valueChanged, this, apply);
        apply();
    }

    // При старте ничего не подключаем: пользователь выбирает сам через
    // «Выбор управления». Никаких всплывающих окон.
    setControllerStatus(tr("Не выбран"));
    logMessage(tr("Управляющий элемент не выбран. Нажмите «Выбор управления», "
                  "чтобы выбрать джойстик или клавиатуру."));
}

MainWindow::~MainWindow() {
    stopTelemetryReceiver();
    delete ui;
}

// ---------------------------------------------------------------------------
// Вспомогательное
// ---------------------------------------------------------------------------

void MainWindow::logMessage(const QString &text) {
    ui->txt_status_bar->append(
        QString("%1  %2").arg(QTime::currentTime().toString("hh:mm:ss"), text));
}

void MainWindow::setControllerStatus(const QString &text) {
    ui->le_controller_status->setText(text);
}

void MainWindow::setVideoStatus(const QString &text) {
    ui->le_video_status->setText(text);
}

void MainWindow::releaseCurrentController() {
    if (m_joystick->isConnected()) {
        logMessage(tr("🔌 Отключён предыдущий контроллер: %1").arg(m_joystick->deviceName()));
        m_joystick->closeDevice();
    }
    m_controlSource = ControlSource::None;
}

// ---------------------------------------------------------------------------
// Выбор управления
// ---------------------------------------------------------------------------

void MainWindow::on_pb_select_ctrl_clicked()
{
    if (!m_selectCtrl) {
        m_selectCtrl = new F_select_ctrl(nullptr);
        m_selectCtrl->setAttribute(Qt::WA_DeleteOnClose);  // удалить при закрытии
        connect(m_selectCtrl, &F_select_ctrl::controllerSelected,
                this, &MainWindow::onControllerSelected);
    } else {
        // окно уже открыто — обновляем список (могли подключить джойстик)
        m_selectCtrl->refreshDevices();
    }
    m_selectCtrl->show();
    m_selectCtrl->raise();
    m_selectCtrl->activateWindow();
}

void MainWindow::onControllerSelected(int deviceIndex, const QString &name)
{
    releaseCurrentController();

    // deviceIndex == -1 — выбрана клавиатура
    if (deviceIndex < 0) {
        m_controlSource = ControlSource::Keyboard;
        setControllerStatus(tr("Клавиатура"));
        logMessage(tr("✅ Управление переключено на клавиатуру"));
        if (m_selectCtrl)
            m_selectCtrl->appendLog(tr("✅ Клавиатура подключена"));
        return;
    }

    if (m_joystick->initialize(deviceIndex)) {
        m_joystick->start(20);  // опрос 50 раз в секунду
        // статус и запись в журнал делает onJoystickConnected()
    } else {
        // причину уже записал onJoystickError()
        m_controlSource = ControlSource::None;
        setControllerStatus(tr("Не выбран"));
        logMessage(tr("❌ Не удалось подключить джойстик: %1").arg(name));
        if (m_selectCtrl)
            m_selectCtrl->appendLog(tr("❌ Не удалось подключить: %1").arg(name));
    }
}

// ---------------------------------------------------------------------------
// Выбор видеопотока
// ---------------------------------------------------------------------------

void MainWindow::on_pb_select_video_clicked()
{
    if (!m_selectVideo) {
        m_selectVideo = new F_select_video(nullptr);
        m_selectVideo->setAttribute(Qt::WA_DeleteOnClose);  // удалить при закрытии
        connect(m_selectVideo, &F_select_video::videoDeviceSelected,
                this, &MainWindow::onVideoDeviceSelected);
    } else {
        m_selectVideo->refreshDevices();
    }
    m_selectVideo->show();
    m_selectVideo->raise();
    m_selectVideo->activateWindow();
}

void MainWindow::onVideoDeviceSelected(const QByteArray &deviceId, const QString &name)
{
    logMessage(tr("… Подключение видеопотока: %1").arg(name));
    m_videoController->start(deviceId);
    // результат придёт через started()/errorOccurred()
}

// ---------------------------------------------------------------------------
// Сигналы джойстика
// ---------------------------------------------------------------------------

void MainWindow::onJoystickConnected(const QString &name) {
    m_controlSource = ControlSource::Joystick;
    setControllerStatus(name);
    logMessage(tr("✅ Джойстик подключён: %1").arg(name));
    if (m_selectCtrl)
        m_selectCtrl->appendLog(tr("✅ Успешно подключено: %1").arg(name));
    ui->statusbar->showMessage("✅ Подключён: " + name, 5000);
}

void MainWindow::onJoystickDisconnected() {
    m_controlSource = ControlSource::None;
    setControllerStatus(tr("Не выбран"));
    logMessage(tr("🔌 Джойстик отключён"));
    if (m_selectCtrl)
        m_selectCtrl->appendLog(tr("🔌 Джойстик отключён"));
    ui->statusbar->showMessage("🔌 Джойстик отключён", 3000);
}

void MainWindow::onJoystickError(const QString &message) {
    logMessage(tr("❌ Ошибка джойстика: %1").arg(message));
    if (m_selectCtrl)
        m_selectCtrl->appendLog(tr("❌ %1").arg(message));
}

void MainWindow::onAxisChanged(int axis, int value) {
    // Пример: обновление статусной строки
    if (axis == 1) { // Левый стик Y
        QString dir = (value < -10000) ? "↑ ВПЕРЁД" : (value > 10000) ? "↓ НАЗАД" : "• СТОП";
        ui->statusbar->showMessage(dir + " (" + QString::number(value) + ")", 200);
    }
    if (axis == 0) { // Левый стик X
        QString dir = (value < -10000) ? "<- ВЛЕВО" : (value > 10000) ? "-> ВПРАВО" : "• СТОП";
        ui->statusbar->showMessage(dir + " (" + QString::number(value) + ")", 200);
    }
}

void MainWindow::onButtonPressed(int button) {
    ui->statusbar->showMessage("🔘 Кнопка " + QString::number(button) + " нажата", 500);
}

void MainWindow::onCommandReady(const QString &commandType, const QVariantMap &data) {
    // Здесь можно отправлять команду по сети
    // Например: m_commandSender->sendCommand(commandType, data);

    // Для отладки — выводим в консоль
    QJsonDocument doc = QJsonDocument::fromVariant(data);
    qDebug() << "📤 Команда:" << commandType << doc.toJson();
}

// ---------------------------------------------------------------------------
// Телеметрия (COM)
// ---------------------------------------------------------------------------

void MainWindow::populateComPorts()
{
    const QString previous = ui->cb_com_port->currentText();
    ui->cb_com_port->clear();
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts())
        ui->cb_com_port->addItem(info.portName());

    const int idx = ui->cb_com_port->findText(previous);
    if (idx >= 0)
        ui->cb_com_port->setCurrentIndex(idx);
}

void MainWindow::on_pb_refresh_com_clicked()
{
    populateComPorts();
}

void MainWindow::on_pb_connect_com_clicked()
{
    if (m_telemetryThread) {
        stopTelemetryReceiver();
        ui->pb_connect_com->setText("Подключиться");
        ui->txt_status_bar->append("🔌 Отключено от COM-порта");
        return;
    }

    const QString portName = ui->cb_com_port->currentText();
    if (portName.isEmpty()) {
        QMessageBox::warning(this, "Внимание", "COM порт не выбран");
        return;
    }
    const qint32 baudRate = ui->cb_baud_rate->currentText().toInt();
    startTelemetryReceiver(portName, baudRate);
}

void MainWindow::startTelemetryReceiver(const QString &portName, qint32 baudRate)
{
    m_telemetryThread = new QThread(this);
    m_telemetryReceiver = new TelemetryReceiver();
    m_telemetryReceiver->moveToThread(m_telemetryThread);

    connect(m_telemetryThread, &QThread::finished, m_telemetryReceiver, &QObject::deleteLater);
    connect(m_telemetryReceiver, &TelemetryReceiver::frameReceived, this, &MainWindow::onTelemetryFrame);
    connect(m_telemetryReceiver, &TelemetryReceiver::connected, this, &MainWindow::onTelemetryConnected);
    connect(m_telemetryReceiver, &TelemetryReceiver::disconnected, this, &MainWindow::onTelemetryDisconnected);
    connect(m_telemetryReceiver, &TelemetryReceiver::errorOccurred, this, &MainWindow::onTelemetryError);

    m_telemetryThread->start();
    QMetaObject::invokeMethod(m_telemetryReceiver, "openPort", Qt::QueuedConnection,
                               Q_ARG(QString, portName), Q_ARG(qint32, baudRate));
}

void MainWindow::stopTelemetryReceiver()
{
    if (!m_telemetryThread)
        return;

    QMetaObject::invokeMethod(m_telemetryReceiver, "closePort", Qt::QueuedConnection);
    m_telemetryThread->quit();
    m_telemetryThread->wait();
    delete m_telemetryThread;
    m_telemetryThread = nullptr;
    m_telemetryReceiver = nullptr;
}

void MainWindow::onTelemetryConnected()
{
    ui->pb_connect_com->setText("Отключиться");
    ui->txt_status_bar->append("✅ COM-порт открыт, приём телеметрии запущен");
}

void MainWindow::onTelemetryDisconnected()
{
    ui->txt_status_bar->append("🔌 COM-порт закрыт");
}

void MainWindow::onTelemetryError(const QString &message)
{
    QMessageBox::critical(this, "Ошибка телеметрии", message);
    ui->txt_status_bar->append("❌ " + message);
    stopTelemetryReceiver();
    ui->pb_connect_com->setText("Подключиться");
}

void MainWindow::onTelemetryFrame(TelemetryFrame_t frame)
{
    ui->txt_hight_RF->setText(QString::number(frame.height_agl_m * 100.0, 'f', 1));
    ui->txt_temperature->setText(QString::number(frame.temperature_c, 'f', 1));
    ui->txt_pressure->setText(QString::number(frame.pressure_mmhg, 'f', 1));
    ui->txt_altitude->setText(QString::number(frame.altitude_m, 'f', 1));
    ui->txt_bat_proc->setText(QString::number(frame.bat_procent));
    ui->txt_width->setText(QString::number(frame.width_gps / 1e7, 'f', 7));
    ui->txt_long->setText(QString::number(frame.longitude_gps / 1e7, 'f', 7));
    ui->txt_angle_north->setText(QString::number(frame.angle_from_north));
}
