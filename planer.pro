QT += core gui qml quick quickcontrols2 network

CONFIG += c++17 release
TARGET = planer
TEMPLATE = app

HEADERS += \
    src/taskstore.h \
    src/pomodoro.h \
    src/cli.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/taskstore.cpp \
    src/pomodoro.cpp \
    src/cli.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
