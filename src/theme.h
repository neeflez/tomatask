#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QProcess>
#include <QSettings>
#include <QTimer>

#include <memory>

// The window's look. On Omarchy it follows the current theme (accent and
// light or dark) unless the user turns that off; otherwise, and everywhere
// else, it uses the mode and accent picked in Tomatask's settings.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)
    Q_PROPERTY(bool light READ light NOTIFY changed)
    // True when an Omarchy theme is present to follow.
    Q_PROPERTY(bool omarchy READ omarchy NOTIFY changed)
    Q_PROPERTY(bool followOmarchy READ followOmarchy WRITE setFollowOmarchy NOTIFY changed)
    Q_PROPERTY(QString customAccent READ customAccent WRITE setCustomAccent NOTIFY changed)
    Q_PROPERTY(bool customLight READ customLight WRITE setCustomLight NOTIFY changed)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {});
    ~Theme() override;

    QString accent() const { return following() ? m_accent : m_customAccent; }
    QString accentForeground() const;
    int radius() const { return m_radius; }
    bool light() const { return following() ? m_omarchyLight : m_customLight; }
    bool omarchy() const { return m_omarchyPresent; }
    bool followOmarchy() const { return m_follow; }
    QString customAccent() const { return m_customAccent; }
    bool customLight() const { return m_customLight; }
    void setFollowOmarchy(bool on);
    void setCustomAccent(const QString &color);
    void setCustomLight(bool on);

    // Reads and keeps the user's choices in this settings file.
    void useSettings(const QString &path);

    static QString readAccent(const QString &path);
    static bool readLight(const QString &path);

signals:
    void changed();

private:
    void reload();
    void refreshRounding();
    bool following() const { return m_follow && m_omarchyPresent; }
    void save();

    QString m_directory;
    QString m_accent = "#FFD60A";
    bool m_omarchyLight = false;
    bool m_omarchyPresent = false;
    bool m_follow = true;
    QString m_customAccent = "#FFD60A";
    bool m_customLight = false;
    std::unique_ptr<QSettings> m_settings;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    int m_radius = 0;
    QProcess m_roundingProcess;
    QTimer m_roundingPoll, m_roundingTimeout;
};
