#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QSerialPort>
#include <QDebug>
#include <QJsonObject>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QFile>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    serial.setPortName("COM7");
    serial.setBaudRate(QSerialPort::Baud115200);
    serial.setDataBits(QSerialPort::Data8);
    serial.setParity(QSerialPort::NoParity);
    serial.setStopBits(QSerialPort::OneStop);
    serial.setFlowControl(QSerialPort::NoFlowControl);

    if (serial.open(QIODevice::ReadWrite)) {
        qDebug() << "Connected to ESP32 bridge on"
                 << serial.portName();
    } else {
        qDebug() << "Serial connection failed:"
                 << serial.errorString();
    }
    if (!loadMotionCommands()) {
        qDebug() << "Failed to load motion commands.";
    }

    connect(&serial, &QSerialPort::readyRead, this, [this]() {
        QByteArray response = serial.readAll();
        QString message = QString::fromUtf8(response).trimmed();


        qDebug().noquote() << "ESP32:" << message;
        ui->textEdit->append("ESP32: " + message);
    });


    ui->Kirimaju->setShortcut(QKeySequence("Q"));
    ui->Kananmaju->setShortcut(QKeySequence("E"));
    ui->Kiri->setShortcut(QKeySequence("A"));
    ui->Kirimundur->setShortcut(QKeySequence("Z"));
    ui->Kananmundur->setShortcut(QKeySequence("X"));
    ui->Kanan->setShortcut(QKeySequence("D"));
    ui->Gerakan1->setShortcut(QKeySequence("1"));
    ui->Exit->setShortcut(QKeySequence("Esc"));

    connect(ui->Kirimaju, &QPushButton::clicked,this, [this]() { sendMotion("Q"); });
    connect(ui->Kananmaju, &QPushButton::clicked,this, [this]() { sendMotion("E"); });
    connect(ui->Kiri, &QPushButton::clicked,this, [this]() { sendMotion("A"); });
    connect(ui->Kirimundur, &QPushButton::clicked,this, [this]() { sendMotion("Z"); });
    connect(ui->Kananmundur, &QPushButton::clicked,this, [this]() { sendMotion("X"); });
    connect(ui->Kanan, &QPushButton::clicked,this, [this]() { sendMotion("D"); });
    connect(ui->Gerakan1, &QPushButton::clicked,this, [this]() { sendMotion("1"); });
}


MainWindow::~MainWindow()
{
    if (serial.isOpen()) {
        serial.close();
    }

    delete ui;
}


void MainWindow::sendMotion(const QString &key)
{
    if (!serial.isOpen()) {
        qDebug() << "Serial port is not open.";
        return;
    }


    QJsonValue value = motionCommands.value(key);

    if (!value.isObject()) {
        qDebug() << "No motion assigned to key:" << key;
        return;
    }


    QJsonObject command = value.toObject();


    QByteArray json =
        QJsonDocument(command).toJson(QJsonDocument::Compact);

    json.append('\n');

    qint64 written = serial.write(json);

    if (written == json.size()) {
        qDebug() << "Motion command queued for serial transmission.";
    } else {
        qDebug() << "Serial write issue:"
                 << serial.errorString();
    }
}


bool MainWindow::loadMotionCommands()
{
    QString path =
        QCoreApplication::applicationDirPath()
        + "/Motion.json";

    qDebug() << "Looking for motion file at:" << path;

    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Cannot open motion file:"
                 << path
                 << file.errorString();
        return false;
    }

    QByteArray data = file.readAll();

    QJsonParseError error;

    QJsonDocument document =
        QJsonDocument::fromJson(data, &error);

    if (error.error != QJsonParseError::NoError) {
        qDebug() << "Invalid JSON:"
                 << error.errorString()
                 << "at offset" << error.offset;
        return false;
    }

    if (!document.isObject()) {
        qDebug() << "JSON root must be an object.";
        return false;
    }

    motionCommands = document.object();

    qDebug() << "Motion commands loaded:"
             << motionCommands.keys();

    return true;
}


void MainWindow::on_Exit_clicked()
{
    QCoreApplication::quit();
}