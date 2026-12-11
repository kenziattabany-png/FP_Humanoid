/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 6.12.0
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QTextEdit>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QWidget *centralwidget;
    QPushButton *Kirimaju;
    QPushButton *Kirimundur;
    QPushButton *Kanan;
    QPushButton *Kiri;
    QPushButton *Gerakan1;
    QPushButton *Exit;
    QTextEdit *textEdit;
    QPushButton *Kananmaju;
    QPushButton *Kananmundur;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName("MainWindow");
        MainWindow->resize(532, 425);
        centralwidget = new QWidget(MainWindow);
        centralwidget->setObjectName("centralwidget");
        Kirimaju = new QPushButton(centralwidget);
        Kirimaju->setObjectName("Kirimaju");
        Kirimaju->setGeometry(QRect(120, 100, 91, 81));
        Kirimundur = new QPushButton(centralwidget);
        Kirimundur->setObjectName("Kirimundur");
        Kirimundur->setGeometry(QRect(120, 280, 91, 81));
        Kanan = new QPushButton(centralwidget);
        Kanan->setObjectName("Kanan");
        Kanan->setGeometry(QRect(260, 190, 101, 81));
        Kiri = new QPushButton(centralwidget);
        Kiri->setObjectName("Kiri");
        Kiri->setGeometry(QRect(90, 190, 101, 81));
        Gerakan1 = new QPushButton(centralwidget);
        Gerakan1->setObjectName("Gerakan1");
        Gerakan1->setGeometry(QRect(400, 30, 91, 81));
        Exit = new QPushButton(centralwidget);
        Exit->setObjectName("Exit");
        Exit->setGeometry(QRect(10, 380, 80, 24));
        textEdit = new QTextEdit(centralwidget);
        textEdit->setObjectName("textEdit");
        textEdit->setGeometry(QRect(20, 20, 171, 61));
        textEdit->setReadOnly(true);
        Kananmaju = new QPushButton(centralwidget);
        Kananmaju->setObjectName("Kananmaju");
        Kananmaju->setGeometry(QRect(240, 100, 91, 81));
        Kananmundur = new QPushButton(centralwidget);
        Kananmundur->setObjectName("Kananmundur");
        Kananmundur->setGeometry(QRect(240, 280, 91, 81));
        MainWindow->setCentralWidget(centralwidget);

        retranslateUi(MainWindow);

        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        MainWindow->setWindowTitle(QCoreApplication::translate("MainWindow", "MainWindow", nullptr));
        Kirimaju->setText(QCoreApplication::translate("MainWindow", "Q", nullptr));
        Kirimundur->setText(QCoreApplication::translate("MainWindow", "Z", nullptr));
        Kanan->setText(QCoreApplication::translate("MainWindow", "D", nullptr));
        Kiri->setText(QCoreApplication::translate("MainWindow", "A", nullptr));
        Gerakan1->setText(QCoreApplication::translate("MainWindow", "1", nullptr));
        Exit->setText(QCoreApplication::translate("MainWindow", "EXIT", nullptr));
        Kananmaju->setText(QCoreApplication::translate("MainWindow", "E", nullptr));
        Kananmundur->setText(QCoreApplication::translate("MainWindow", "X", nullptr));
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
