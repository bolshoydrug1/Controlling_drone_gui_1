#ifndef F_SELECT_CTRL_H
#define F_SELECT_CTRL_H

#include <QWidget>

namespace Ui {
class F_select_ctrl;
}

/**
 * @brief Окно выбора управляющего элемента: клавиатура или один из джойстиков.
 *
 * Само ничего не подключает — сообщает выбор сигналом controllerSelected(),
 * а результат подключения ему возвращают через appendLog().
 */
class F_select_ctrl : public QWidget
{
    Q_OBJECT

public:
    explicit F_select_ctrl(QWidget *parent = nullptr);
    ~F_select_ctrl();

    /// Дописывает строку в журнал этого окна.
    void appendLog(const QString &message);

    /// Заново опрашивает систему: клавиатура + все подключённые джойстики.
    void refreshDevices();

signals:
    /// deviceIndex == -1 означает «клавиатура», иначе — индекс джойстика.
    void controllerSelected(int deviceIndex, const QString &name);

private slots:
    void onConnectClicked();

private:
    Ui::F_select_ctrl *ui;
};

#endif // F_SELECT_CTRL_H
