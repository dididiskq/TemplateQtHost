#pragma once

#include <QObject>
#include <QSettings>
#include <QMap>
#include <QVariant>
#include <QMutex>
#include <QFileSystemWatcher>
#include "../core/Singleton.h"

class ConfigManager : public QObject, public Singleton<ConfigManager>
{
    Q_OBJECT

public:
    explicit ConfigManager(QObject* parent = nullptr);
    ~ConfigManager() override;

    bool load(const QString& filePath);
    bool save(const QString& filePath = QString());

    void set(const QString& key, const QVariant& value);
    void set(const QString& group, const QString& key, const QVariant& value);
    
    QVariant get(const QString& key, const QVariant& defaultValue = QVariant()) const;
    QVariant get(const QString& group, const QString& key, const QVariant& defaultValue = QVariant()) const;
    
    template<typename T>
    T getValue(const QString& key, const T& defaultValue = T()) const {
        return get(key, QVariant(defaultValue)).value<T>();
    }
    
    template<typename T>
    T getValue(const QString& group, const QString& key, const T& defaultValue = T()) const {
        return get(group, key, QVariant(defaultValue)).value<T>();
    }

    bool contains(const QString& key) const;
    bool contains(const QString& group, const QString& key) const;

    void remove(const QString& key);
    void remove(const QString& group, const QString& key);
    void clear();

    QStringList allKeys() const;
    QStringList allKeys(const QString& group) const;
    QStringList childGroups() const;

    void beginGroup(const QString& group);
    void endGroup();
    QString currentGroup() const;

    void enableAutoReload(bool enabled);
    bool isAutoReloadEnabled() const { return m_autoReload; }

    void reload();

signals:
    void configChanged(const QString& key, const QVariant& value);
    void configReloaded();
    void errorOccurred(const QString& error);

private:
    QString makeKey(const QString& group, const QString& key) const;
    void setupFileWatcher(const QString& filePath);
    void onFileChanged(const QString& path);

    mutable QMutex m_mutex;
    QMap<QString, QVariant> m_configData;
    QSettings* m_settings = nullptr;
    QString m_filePath;
    QString m_currentGroup;
    
    QFileSystemWatcher* m_fileWatcher = nullptr;
    QAtomicInteger<bool> m_autoReload{false};
    QAtomicInteger<bool> m_modified{false};
    
    static const QString DEFAULT_GROUP;
};
