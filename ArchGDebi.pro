QT += core gui widgets
CONFIG += c++17

SOURCES += main.cpp \
    mainwindow.cpp \
    pacmanprocess.cpp \
    packagereader.cpp

HEADERS += mainwindow.h \
    pacmanprocess.h \
    packagereader.h

FORMS += mainwindow.ui

# 删掉这一行：RESOURCES += res.qrc

TARGET = archgdebi
