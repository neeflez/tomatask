QT += core gui qml quick quickcontrols2 network svg

CONFIG += c++17 release
TARGET = planer
TEMPLATE = app
VERSION = 0.1.0

# Native icons and names for the Windows and macOS builds.
win32 {
    RC_ICONS = packaging/windows/planer.ico
    QMAKE_TARGET_DESCRIPTION = Planer
    QMAKE_TARGET_PRODUCT = Planer
}
macx {
    TARGET = Planer
    ICON = packaging/macos/Planer.icns
    QMAKE_TARGET_BUNDLE_PREFIX = io.github.neeflez
}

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
