QT += core gui quick quickcontrols2 testlib
CONFIG += c++17 testcase
TARGET = planer_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/taskstore.h ../src/pomodoro.h ../src/cli.h ../src/theme.h ../src/translator.h
SOURCES += planer_tests.cpp ../src/taskstore.cpp ../src/pomodoro.cpp ../src/cli.cpp ../src/theme.cpp ../src/translator.cpp
DEFINES += SRCDIR=\\\"$$PWD\\\"
