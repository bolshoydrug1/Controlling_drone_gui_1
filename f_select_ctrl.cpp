#include "f_select_ctrl.h"
#include "ui_f_select_ctrl.h"
#include "joystick_CTRL/joystick_ctrl.h"

#include <QListWidgetItem>
#include <QTime>

namespace {
constexpr int kKeyboardDeviceIndex = -1; // «устройство» клавиатуры
}

F_select_ctrl::F_select_ctrl(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::F_select_ctrl)
{
    ui->setupUi(this);

    connect(ui->pb_refresh, &QPushButton::clicked,
            this, &F_select_ctrl::refreshDevices);
    connect(ui->pb_connect, &QPushButton::clicked,
            this, &F_select_ctrl::onConnectClicked);
    // двойной клик по устройству = подключить
    connect(ui->lw_controllers, &QListWidget::itemDoubleClicked,
            this, &F_select_ctrl::onConnectClicked);

    refreshDevices();
}

F_select_ctrl::~F_select_ctrl()
{
    delete ui;
}

void F_select_ctrl::appendLog(const QString &message)
{
    ui->txt_status_management->append(
        QString("%1  %2").arg(QTime::currentTime().toString("hh:mm:ss"), message));
}

void F_select_ctrl::refreshDevices()
{
    ui->lw_controllers->clear();

    // Клавиатура — всегда доступный вариант
    auto *keyboardItem = new QListWidgetItem(tr("Клавиатура"), ui->lw_controllers);
    keyboardItem->setData(Qt::UserRole, kKeyboardDeviceIndex);

    // Все джойстики, которые видит система
    const QList<JoystickInfo> joysticks = JoystickController::availableJoysticks();
    for (const JoystickInfo &info : joysticks) {
        const QString label = tr("Джойстик %1: %2  (оси: %3, кнопки: %4)")
                                  .arg(info.index)
                                  .arg(info.name)
                                  .arg(info.axes)
                                  .arg(info.buttons);
        auto *item = new QListWidgetItem(label, ui->lw_controllers);
        item->setData(Qt::UserRole, info.index);
    }

    if (joysticks.isEmpty()) {
        appendLog(tr("ℹ Джойстики не найдены — доступна только клавиатура."));
    } else {
        appendLog(tr("ℹ Найдено джойстиков: %1").arg(joysticks.size()));
    }

    ui->lw_controllers->setCurrentRow(0);
}

void F_select_ctrl::onConnectClicked()
{
    QListWidgetItem *item = ui->lw_controllers->currentItem();
    if (!item) {
        appendLog(tr("⚠ Не выбран управляющий элемент."));
        return;
    }

    const int deviceIndex = item->data(Qt::UserRole).toInt();
    appendLog(tr("… Подключение: %1").arg(item->text()));

    emit controllerSelected(deviceIndex, item->text());
}
