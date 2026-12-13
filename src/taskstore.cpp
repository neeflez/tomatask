#include "taskstore.h"

#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>
#include <algorithm>

namespace {
constexpr int UndoLimit = 200;

QVariantMap toMap(const QJsonObject &task) {
    QVariantMap map = task.toVariantMap();
    map.insert("pomodoros", task.value("pomodoros").toInt());
    map.insert("done", task.value("done").toBool());
    return map;
}

// Open tasks first, in the order they were added; finished ones after them.
QVariantList ordered(QList<QJsonObject> tasks) {
    std::stable_sort(tasks.begin(), tasks.end(), [](const QJsonObject &a, const QJsonObject &b) {
        return !a.value("done").toBool() && b.value("done").toBool();
    });
    QVariantList list;
    for (const auto &task : tasks)
        list.append(toMap(task));
    return list;
}
}

TaskStore::TaskStore(const QString &path, QObject *parent)
    : QObject(parent), m_path(path.isEmpty() ? defaultPath() : path) {
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(120);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { m_debounce.start(); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { m_debounce.start(); });
    connect(&m_debounce, &QTimer::timeout, this, &TaskStore::externalChange);
    load();
    watch();
}

QString TaskStore::defaultPath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/tomatask/tasks.json";
}

bool TaskStore::isDate(const QString &date) {
    return QDate::fromString(date, Qt::ISODate).isValid() && date.size() == 10;
}

int TaskStore::indexOf(const QString &id) const {
    for (int i = 0; i < m_tasks.size(); ++i)
        if (m_tasks.at(i).toObject().value("id").toString() == id)
            return i;
    return -1;
}

QString TaskStore::add(const QString &title, const QString &date) {
    const QString text = title.simplified();
    if (text.isEmpty() || (!date.isEmpty() && !isDate(date)))
        return {};
    const QJsonArray before = m_tasks;
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
    m_tasks.append(QJsonObject{
        {"id", id},
        {"title", text},
        {"date", date},
        {"done", false},
        {"pomodoros", 0},
        {"created", QDateTime::currentDateTime().toString(Qt::ISODate)},
    });
    commit(before);
    emit taskAdded(task(id));
    return id;
}

void TaskStore::setDone(const QString &id, bool done) {
    const int i = indexOf(id);
    if (i < 0 || m_tasks.at(i).toObject().value("done").toBool() == done)
        return;
    const QJsonArray before = m_tasks;
    QJsonObject task = m_tasks.at(i).toObject();
    task.insert("done", done);
    if (done)
        task.insert("doneAt", QDateTime::currentDateTime().toString(Qt::ISODate));
    else
        task.remove("doneAt");
    m_tasks.replace(i, task);
    commit(before);
    if (done)
        emit taskDone(this->task(id));
}

void TaskStore::toggle(const QString &id) {
    const int i = indexOf(id);
    if (i >= 0)
        setDone(id, !m_tasks.at(i).toObject().value("done").toBool());
}

void TaskStore::remove(const QString &id) {
    const int i = indexOf(id);
    if (i < 0)
        return;
    const QJsonArray before = m_tasks;
    m_tasks.removeAt(i);
    commit(before);
}

void TaskStore::rename(const QString &id, const QString &title) {
    const int i = indexOf(id);
    const QString text = title.simplified();
    if (i < 0 || text.isEmpty() || m_tasks.at(i).toObject().value("title").toString() == text)
        return;
    const QJsonArray before = m_tasks;
    QJsonObject task = m_tasks.at(i).toObject();
    task.insert("title", text);
    m_tasks.replace(i, task);
    commit(before);
}

void TaskStore::move(const QString &id, const QString &date) {
    const int i = indexOf(id);
    if (i < 0 || (!date.isEmpty() && !isDate(date)) || m_tasks.at(i).toObject().value("date").toString() == date)
        return;
    const QJsonArray before = m_tasks;
    QJsonObject task = m_tasks.at(i).toObject();
    task.insert("date", date);
    m_tasks.replace(i, task);
    commit(before);
}

void TaskStore::addPomodoro(const QString &id) {
    const int i = indexOf(id);
    if (i < 0)
        return;
    const QJsonArray before = m_tasks;
    QJsonObject task = m_tasks.at(i).toObject();
    task.insert("pomodoros", task.value("pomodoros").toInt() + 1);
    m_tasks.replace(i, task);
    commit(before);
}

QVariantList TaskStore::tasksFor(const QString &date, int) const {
    QList<QJsonObject> found;
    for (const auto &value : m_tasks)
        if (value.toObject().value("date").toString() == date)
            found.append(value.toObject());
    return ordered(found);
}

QVariantList TaskStore::overdue(const QString &today, int) const {
    QList<QJsonObject> found;
    for (const auto &value : m_tasks) {
        const QJsonObject task = value.toObject();
        const QString date = task.value("date").toString();
        if (!task.value("done").toBool() && !date.isEmpty() && date < today)
            found.append(task);
    }
    std::stable_sort(found.begin(), found.end(), [](const QJsonObject &a, const QJsonObject &b) {
        return a.value("date").toString() < b.value("date").toString();
    });
    return ordered(found);
}

QVariantMap TaskStore::monthSummary(int year, int month, int) const {
    // Covers the weeks of the neighbouring months that the grid also shows.
    const QDate first(year, month, 1);
    const QString from = first.addDays(-7).toString(Qt::ISODate);
    const QString to = first.addMonths(1).addDays(14).toString(Qt::ISODate);
    QVariantMap summary;
    for (const auto &value : m_tasks) {
        const QJsonObject task = value.toObject();
        const QString date = task.value("date").toString();
        if (date.isEmpty() || date < from || date > to)
            continue;
        QVariantMap day = summary.value(date).toMap();
        const QString key = task.value("done").toBool() ? "done" : "open";
        day.insert(key, day.value(key).toInt() + 1);
        summary.insert(date, day);
    }
    return summary;
}

QVariantMap TaskStore::task(const QString &id, int) const {
    const int i = indexOf(id);
    return i < 0 ? QVariantMap() : toMap(m_tasks.at(i).toObject());
}

void TaskStore::undo() {
    if (m_undo.isEmpty())
        return;
    m_redo.append(m_tasks);
    m_tasks = m_undo.takeLast();
    ++m_revision;
    save();
    emit changed();
}

void TaskStore::redo() {
    if (m_redo.isEmpty())
        return;
    m_undo.append(m_tasks);
    m_tasks = m_redo.takeLast();
    ++m_revision;
    save();
    emit changed();
}

void TaskStore::commit(const QJsonArray &before) {
    m_undo.append(before);
    if (m_undo.size() > UndoLimit)
        m_undo.removeFirst();
    m_redo.clear();
    ++m_revision;
    save();
    emit changed();
}

bool TaskStore::load() {
    QFile file(m_path);
    if (!file.exists()) {
        m_tasks = {};
        setError({});
        return true;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        setError(tr("Cannot read %1").arg(m_path));
        return false;
    }
    const QByteArray data = file.readAll();
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        // Never overwrite a file we could not understand: keep it, say so,
        // and stop saving until it is fixed or removed.
        setError(tr("%1 is damaged; fix or remove it.").arg(m_path));
        return false;
    }
    m_tasks = document.object().value("tasks").toArray();
    m_lastWritten = data;
    setError({});
    return true;
}

bool TaskStore::save() {
    if (!m_error.isEmpty() && QFile::exists(m_path))
        return false;
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    const QByteArray data = QJsonDocument(QJsonObject{{"version", 1}, {"tasks", m_tasks}}).toJson();
    // QSaveFile writes beside the target and renames, so a crash mid-write
    // never leaves half a file.
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        setError(tr("Cannot save %1").arg(m_path));
        return false;
    }
    m_lastWritten = data;
    setError({});
    watch();
    return true;
}

void TaskStore::setError(const QString &error) {
    if (error == m_error)
        return;
    m_error = error;
    emit errorChanged();
}

void TaskStore::watch() {
    // A save renames a new file over the old one, which drops it from the
    // watch, so the directory is watched too and both are re-armed each time.
    const auto paths = m_watcher.files() + m_watcher.directories();
    if (!paths.isEmpty())
        m_watcher.removePaths(paths);
    const QString directory = QFileInfo(m_path).absolutePath();
    if (QFileInfo::exists(directory))
        m_watcher.addPath(directory);
    if (QFileInfo::exists(m_path))
        m_watcher.addPath(m_path);
}

void TaskStore::externalChange() {
    watch();
    QFile file(m_path);
    QByteArray data;
    if (file.open(QIODevice::ReadOnly))
        data = file.readAll();
    if (data == m_lastWritten)
        return;
    // Someone else changed the list; their version wins, and undo would
    // otherwise bring back a list that no longer exists.
    if (load()) {
        m_undo.clear();
        m_redo.clear();
        ++m_revision;
        emit changed();
    }
}
