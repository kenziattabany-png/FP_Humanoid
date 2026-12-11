
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSerialPort>
#include <QString>
#include <QJsonObject>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_Exit_clicked();

private:
    Ui::MainWindow *ui;
    QSerialPort serial;
    QJsonObject motionCommands;
    bool loadMotionCommands();
    void sendMotion(const QString &key);
};

#endif // MAINWINDOW_H



