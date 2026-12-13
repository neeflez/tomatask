#include "pomodoro.h"

#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSaveFile>
#include <QStandardPaths>
#include <cmath>

namespace {
QString defaultSettingsPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/tomatask/tomatask.conf";
}
}

Pomodoro::Pomodoro(const QString &settingsPath, const QString &statePath, bool notify, QObject *parent)
    : QObject(parent),
      m_settings(settingsPath.isEmpty() ? defaultSettingsPath() : settingsPath, QSettings::IniFormat),
      m_statePath(statePath), m_notify(notify) {
    m_focus = qBound(1, m_settings.value("timer/focus", 25).toInt(), 180);
    m_short = qBound(1, m_settings.value("timer/short", 5).toInt(), 60);
    m_long = qBound(1, m_settings.value("timer/long", 15).toInt(), 120);
    m_every = qBound(2, m_settings.value("timer/every", 4).toInt(), 12);
    m_autoStart = m_settings.value("timer/autoStart", false).toBool();
    m_sound = m_settings.value("timer/sound", false).toBool();
    m_showInBar = m_settings.value("bar/show", true).toBool();

    m_timer.setInterval(250);
    connect(&m_timer, &QTimer::timeout, this, &Pomodoro::onTick);
    writeState();
}

QString Pomodoro::defaultStatePath() {
    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    return (runtime.isEmpty() ? QDir::tempPath() : runtime) + "/tomatask/pomodoro.json";
}

int Pomodoro::minutesFor(const QString &phase) const {
    return phase == "focus" ? m_focus : phase == "short" ? m_short : m_long;
}

int Pomodoro::total() const { return minutesFor(m_phase) * 60; }

int Pomodoro::remaining() const {
    if (m_running)
        return qMax(0, int(std::ceil(QDateTime::currentDateTime().msecsTo(m_endsAt) / 1000.0)));
    return m_pausedRemaining < 0 ? total() : m_pausedRemaining;
}

int Pomodoro::doneToday() const {
    const QString today = QDate::currentDate().toString(Qt::ISODate);
    return m_settings.value("stats/date").toString() == today ? m_settings.value("stats/done").toInt() : 0;
}

void Pomodoro::setTaskId(const QString &id) {
    if (id == m_taskId)
        return;
    m_taskId = id;
    writeState();
    emit changed();
}

void Pomodoro::setTaskTitle(const QString &title) {
    if (title == m_taskTitle)
        return;
    m_taskTitle = title;
    writeState();
    emit changed();
}

void Pomodoro::toggle() { m_running ? pause() : start(); }

void Pomodoro::start() {
    if (m_running)
        return;
    m_endsAt = QDateTime::currentDateTime().addSecs(remaining());
    m_pausedRemaining = -1;
    m_running = true;
    m_timer.start();
    writeState();
    emit changed();
    emit tick();
}

void Pomodoro::pause() {
    if (!m_running)
        return;
    m_pausedRemaining = remaining();
    m_running = false;
    m_timer.stop();
    writeState();
    emit changed();
    emit tick();
}

void Pomodoro::reset() {
    m_running = false;
    m_timer.stop();
    m_pausedRemaining = -1;
    writeState();
    emit changed();
    emit tick();
}

void Pomodoro::skip() { advance(false); }

void Pomodoro::complete() { advance(true); }

void Pomodoro::onTick() {
    emit tick();
    if (m_running && remaining() == 0)
        complete();
}

void Pomodoro::advance(bool counted) {
    const QString finished = m_phase;
    const bool wasRunning = m_running;
    if (finished == "focus") {
        // A skipped focus session still moves the cycle on, so the long
        // break comes when expected, but only a finished one is counted.
        m_cycle = (m_cycle + 1) % m_every;
        if (counted) {
            const QString today = QDate::currentDate().toString(Qt::ISODate);
            const int done = doneToday() + 1;
            m_settings.setValue("stats/date", today);
            m_settings.setValue("stats/done", done);
            m_settings.sync();
        }
        m_phase = m_cycle == 0 ? "long" : "short";
    } else {
        m_phase = "focus";
    }
    m_pausedRemaining = -1;
    m_running = false;
    m_timer.stop();

    if (counted) {
        if (finished == "focus") {
            emit focusCompleted(m_taskId);
            notifyDesktop(tr("Focus done"), m_phase == "long" ? tr("Time for a long break (%1 min).").arg(m_long)
                                                              : tr("Time for a short break (%1 min).").arg(m_short));
        } else {
            emit breakCompleted();
            notifyDesktop(tr("Break over"), tr("Back to work (%1 min).").arg(m_focus));
        }
    }

    // Breaks start on their own only when asked; a new focus session after a
    // break always waits for the user, so it never starts while they're away.
    if (counted && m_autoStart && m_phase != "focus" && wasRunning)
        start();
    else
        writeState();
    emit changed();
    emit tick();
}

void Pomodoro::writeState() const {
    if (m_statePath.isEmpty())
        return;
    QDir().mkpath(QFileInfo(m_statePath).absolutePath());
    const QJsonObject state{
        {"pid", QCoreApplication::applicationPid()},
        {"phase", m_phase},
        {"running", m_running},
        {"endsAt", m_running ? m_endsAt.toMSecsSinceEpoch() : 0},
        {"remaining", remaining()},
        {"total", total()},
        {"task", m_taskTitle},
        {"doneToday", doneToday()},
    };
    QSaveFile file(m_statePath);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(state).toJson(QJsonDocument::Compact));
        file.commit();
    }
}

namespace {
const char *Chime = "/usr/share/sounds/freedesktop/stereo/complete.oga";

QString player() {
    for (const char *name : {"pw-play", "paplay"}) {
        const QString path = QStandardPaths::findExecutable(name);
        if (!path.isEmpty())
            return path;
    }
    return {};
}
}

bool Pomodoro::soundAvailable() const { return QFile::exists(Chime) && !player().isEmpty(); }

void Pomodoro::notifyDesktop(const QString &title, const QString &body) {
    if (!m_notify)
        return;
    const QString notifySend = QStandardPaths::findExecutable("notify-send");
    const bool notified = !notifySend.isEmpty() && QProcess::startDetached(notifySend, {"-a", "Tomatask", "-i", "tomatask", title, body});
    // Off by default: sound is opt-in, never a surprise.
    if (m_sound && soundAvailable())
        QProcess::startDetached(player(), {Chime});
    emit alert(title, body, notified);
}

void Pomodoro::saveSettings() {
    m_settings.setValue("timer/focus", m_focus);
    m_settings.setValue("timer/short", m_short);
    m_settings.setValue("timer/long", m_long);
    m_settings.setValue("timer/every", m_every);
    m_settings.setValue("timer/autoStart", m_autoStart);
    m_settings.setValue("timer/sound", m_sound);
    m_settings.setValue("bar/show", m_showInBar);
    m_settings.sync();
    if (!m_running)
        writeState();
    emit settingsChanged();
    emit changed();
    emit tick();
}

void Pomodoro::setFocusMinutes(int minutes) {
    minutes = qBound(1, minutes, 180);
    if (minutes != m_focus) { m_focus = minutes; saveSettings(); }
}

void Pomodoro::setShortMinutes(int minutes) {
    minutes = qBound(1, minutes, 60);
    if (minutes != m_short) { m_short = minutes; saveSettings(); }
}

void Pomodoro::setLongMinutes(int minutes) {
    minutes = qBound(1, minutes, 120);
    if (minutes != m_long) { m_long = minutes; saveSettings(); }
}

void Pomodoro::setLongEvery(int count) {
    count = qBound(2, count, 12);
    if (count != m_every) { m_every = count; m_cycle %= m_every; saveSettings(); }
}

void Pomodoro::setAutoStart(bool on) {
    if (on != m_autoStart) { m_autoStart = on; saveSettings(); }
}

void Pomodoro::setShowInBar(bool on) {
    if (on != m_showInBar) { m_showInBar = on; saveSettings(); }
}

// Read-only look at the Omarchy bar layout: Tomatask never edits it.
bool Pomodoro::barWidgetInstalled() const {
    QFile file(QDir::homePath() + "/.config/omarchy/shell.json");
    return file.open(QIODevice::ReadOnly) && file.readAll().contains("tomatask status");
}

void Pomodoro::setSound(bool on) {
    if (on != m_sound) { m_sound = on; saveSettings(); }
}
