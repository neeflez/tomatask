#pragma once

#include <QFileSystemWatcher>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

// The task list: every task is a title, an optional day (yyyy-MM-dd), a done
// flag and how many pomodoros went into it. The list lives in one JSON file,
// saved after every change, so nothing is ever left unsaved. The file is
// watched as well, because `tomatask add` from a terminal or an agent writes the
// same file while the window is open.
class TaskStore : public QObject {
    Q_OBJECT
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY changed)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    explicit TaskStore(const QString &path = {}, QObject *parent = nullptr);

    static QString defaultPath();

    int revision() const { return m_revision; }
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    QString error() const { return m_error; }
    QString path() const { return m_path; }
    QJsonArray tasks() const { return m_tasks; }

    // Each returns the task's id, or an empty string when nothing changed.
    Q_INVOKABLE QString add(const QString &title, const QString &date);
    Q_INVOKABLE void setDone(const QString &id, bool done);
    Q_INVOKABLE void toggle(const QString &id);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void rename(const QString &id, const QString &title);
    Q_INVOKABLE void move(const QString &id, const QString &date);
    Q_INVOKABLE void addPomodoro(const QString &id);

    // The extra revision argument lets a QML binding re-run when the list
    // changes: backend.tasksFor(day, backend.revision).
    Q_INVOKABLE QVariantList tasksFor(const QString &date, int revision = 0) const;
    Q_INVOKABLE QVariantList overdue(const QString &today, int revision = 0) const;
    Q_INVOKABLE QVariantMap monthSummary(int year, int month, int revision = 0) const;
    Q_INVOKABLE QVariantMap task(const QString &id, int revision = 0) const;

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    static bool isDate(const QString &date);

signals:
    void changed();
    void errorChanged();
    // For hooks: a task was added, or ticked off.
    void taskAdded(const QVariantMap &task);
    void taskDone(const QVariantMap &task);

private:
    int indexOf(const QString &id) const;
    void commit(const QJsonArray &before);
    bool load();
    bool save();
    void setError(const QString &error);
    void watch();
    void externalChange();

    QString m_path;
    QJsonArray m_tasks;
    QList<QJsonArray> m_undo, m_redo;
    QByteArray m_lastWritten;
    QString m_error;
    int m_revision = 0;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
};
