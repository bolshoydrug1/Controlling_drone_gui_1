#include "f_select_video.h"
#include "ui_f_select_video.h"

#include <QCameraDevice>
#include <QMediaDevices>
#include <QListWidgetItem>
#include <QTime>

F_select_video::F_select_video(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::F_select_video)
{
    ui->setupUi(this);

    connect(ui->pb_refresh, &QPushButton::clicked,
            this, &F_select_video::refreshDevices);
    connect(ui->pb_connect, &QPushButton::clicked,
            this, &F_select_video::onConnectClicked);
    // двойной клик по устройству = подключить
    connect(ui->lw_video_devices, &QListWidget::itemDoubleClicked,
            this, &F_select_video::onConnectClicked);

    refreshDevices();
}

F_select_video::~F_select_video()
{
    delete ui;
}

void F_select_video::appendLog(const QString &message)
{
    ui->txt_status->append(
        QString("%1  %2").arg(QTime::currentTime().toString("hh:mm:ss"), message));
}

void F_select_video::refreshDevices()
{
    ui->lw_video_devices->clear();

    const QList<QCameraDevice> cameras = QMediaDevices::videoInputs();
    for (const QCameraDevice &cam : cameras) {
        auto *item = new QListWidgetItem(cam.description(), ui->lw_video_devices);
        item->setData(Qt::UserRole, cam.id());
    }

    if (cameras.isEmpty()) {
        appendLog(tr("ℹ Видеоустройства не найдены."));
    } else {
        appendLog(tr("ℹ Найдено видеоустройств: %1").arg(cameras.size()));
    }

    if (ui->lw_video_devices->count() > 0)
        ui->lw_video_devices->setCurrentRow(0);
}

void F_select_video::onConnectClicked()
{
    QListWidgetItem *item = ui->lw_video_devices->currentItem();
    if (!item) {
        appendLog(tr("⚠ Не выбрано видеоустройство."));
        return;
    }

    const QByteArray deviceId = item->data(Qt::UserRole).toByteArray();
    appendLog(tr("… Подключение: %1").arg(item->text()));

    emit videoDeviceSelected(deviceId, item->text());
}
