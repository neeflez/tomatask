#pragma once

#include <QDateTime>
#include <QObject>
#include <QSettings>
#include <QTimer>

// The pomodoro timer: focus, then a short break, and a long break after every
// few focus sessions. It counts down to a fixed end time rather than counting
// ticks, so a busy or suspended machine does not stretch a session. Its state
// is written to a small file that `tomatask status` reads for the Omarchy bar.
class Pomodoro : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString phase READ phase NOTIFY changed)
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(bool started READ started NOTIFY changed)
    Q_PROPERTY(int remaining READ remaining NOTIFY tick)
    Q_PROPERTY(int total READ total NOTIFY changed)
    Q_PROPERTY(int cycle READ cycle NOTIFY changed)
    Q_PROPERTY(int doneToday READ doneToday NOTIFY changed)
    Q_PROPERTY(QString taskId READ taskId WRITE setTaskId NOTIFY changed)
    Q_PROPERTY(QString taskTitle READ taskTitle WRITE setTaskTitle NOTIFY changed)
    Q_PROPERTY(int focusMinutes READ focusMinutes WRITE setFocusMinutes NOTIFY settingsChanged)
    Q_PROPERTY(int shortMinutes READ shortMinutes WRITE setShortMinutes NOTIFY settingsChanged)
    Q_PROPERTY(int longMinutes READ longMinutes WRITE setLongMinutes NOTIFY settingsChanged)
    Q_PROPERTY(int longEvery READ longEvery WRITE setLongEvery NOTIFY settingsChanged)
    Q_PROPERTY(bool autoStart READ autoStart WRITE setAutoStart NOTIFY settingsChanged)
    Q_PROPERTY(bool sound READ sound WRITE setSound NOTIFY settingsChanged)
    Q_PROPERTY(bool soundAvailable READ soundAvailable CONSTANT)
    // Whether `tomatask status` shows anything in the Omarchy bar.
    Q_PROPERTY(bool showInBar READ showInBar WRITE setShowInBar NOTIFY settingsChanged)
    // Whether the bar widget is set up in the user's Omarchy bar at all.
    Q_PROPERTY(bool barWidgetInstalled READ barWidgetInstalled NOTIFY settingsChanged)

public:
    // An empty statePath keeps the bar file out of tests; notify=false keeps
    // desktop notifications and sounds out of them too.
    explicit Pomodoro(const QString &settingsPath = {}, const QString &statePath = {}, bool notify = true,
                      QObject *parent = nullptr);

    static QString defaultStatePath();

    QString phase() const { return m_phase; }
    bool running() const { return m_running; }
    bool started() const { return m_running || remaining() != total(); }
    int remaining() const;
    int total() const;
    int cycle() const { return m_cycle; }
    int doneToday() const;
    QString taskId() const { return m_taskId; }
    QString taskTitle() const { return m_taskTitle; }
    void setTaskId(const QString &id);
    void setTaskTitle(const QString &title);

    int focusMinutes() const { return m_focus; }
    int shortMinutes() const { return m_short; }
    int longMinutes() const { return m_long; }
    int longEvery() const { return m_every; }
    bool autoStart() const { return m_autoStart; }
    bool sound() const { return m_sound; }
    bool soundAvailable() const;
    bool showInBar() const { return m_showInBar; }
    void setShowInBar(bool on);
    bool barWidgetInstalled() const;
    void setFocusMinutes(int minutes);
    void setShortMinutes(int minutes);
    void setLongMinutes(int minutes);
    void setLongEvery(int count);
    void setAutoStart(bool on);
    void setSound(bool on);

    Q_INVOKABLE void toggle();
    Q_INVOKABLE void start();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void reset();
    Q_INVOKABLE void skip();

    // Ends the current phase as if its time ran out.
    void complete();

signals:
    void changed();
    void tick();
    void settingsChanged();
    void focusCompleted(const QString &taskId);
    void breakCompleted();
    // A phase ended; the window shows it, and takes the user's attention
    // itself where there is no notification daemon to do it.
    void alert(const QString &title, const QString &body, bool desktopNotified);

private:
    void advance(bool counted);
    void onTick();
    void writeState() const;
    void notifyDesktop(const QString &title, const QString &body);
    void saveSettings();
    int minutesFor(const QString &phase) const;

    QSettings m_settings;
    QString m_statePath;
    bool m_notify;
    QString m_phase = "focus";
    bool m_running = false;
    QDateTime m_endsAt;
    int m_pausedRemaining = -1;
    int m_cycle = 0;
    QString m_taskId, m_taskTitle;
    int m_focus = 25, m_short = 5, m_long = 15, m_every = 4;
    bool m_autoStart = false, m_sound = false, m_showInBar = true;
    QTimer m_timer;
};
