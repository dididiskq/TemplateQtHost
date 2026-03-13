#include "ConfigManager.h"
#include <QDir>
#include <QDebug>

const QString ConfigManager::DEFAULT_GROUP = "General";

ConfigManager::ConfigManager(QObject* parent)
    : QObject(parent)
{
}

ConfigManager::~ConfigManager()
{
    if (m_settings) {
        if (m_modified.loadRelaxed()) {
            save();
        }
        delete m_settings;
    }
}

bool ConfigManager::load(const QString& filePath)
{
    QMutexLocker locker(&m_mutex);

    if (!QFile::exists(filePath)) {
        qWarning() << "Config file does not exist:" << filePath;
        m_filePath = filePath;
        m_settings = new QSettings(filePath, QSettings::IniFormat, this);
        return false;
    }

    m_filePath = filePath;
    
    if (m_settings) {
        delete m_settings;
    }
    
    m_settings = new QSettings(filePath, QSettings::IniFormat, this);
    
    if (m_settings->status() != QSettings::NoError) {
        QString error = QString("Failed to load config file: %1").arg(m_settings->status());
        qCritical() << error;
        emit errorOccurred(error);
        return false;
    }

    m_configData.clear();
    
    QStringList allKeys = m_settings->allKeys();
    for (const QString& key : allKeys) {
        QVariant value = m_settings->value(key);
        m_configData[key] = value;
    }

    setupFileWatcher(filePath);

    qDebug() << "Config loaded from:" << filePath << "with" << m_configData.size() << "keys";
    return true;
}

bool ConfigManager::save(const QString& filePath)
{
    QMutexLocker locker(&m_mutex);

    QString savePath = filePath.isEmpty() ? m_filePath : filePath;
    if (savePath.isEmpty()) {
        qCritical() << "No config file path specified";
        return false;
    }

    QSettings settings(savePath, QSettings::IniFormat);
    
    if (settings.status() != QSettings::NoError) {
        QString error = QString("Failed to save config file: %1").arg(settings.status());
        qCritical() << error;
        emit errorOccurred(error);
        return false;
    }

    settings.clear();
    
    for (auto it = m_configData.begin(); it != m_configData.end(); ++it) {
        settings.setValue(it.key(), it.value());
    }

    settings.sync();
    m_modified.storeRelaxed(false);

    qDebug() << "Config saved to:" << savePath;
    return true;
}

void ConfigManager::set(const QString& key, const QVariant& value)
{
    set(QString(), key, value);
}

void ConfigManager::set(const QString& group, const QString& key, const QVariant& value)
{
    QMutexLocker locker(&m_mutex);

    QString fullKey = makeKey(group, key);
    
    bool changed = !m_configData.contains(fullKey) || m_configData[fullKey] != value;
    
    m_configData[fullKey] = value;
    m_modified.storeRelaxed(true);

    if (m_settings) {
        m_settings->setValue(fullKey, value);
    }

    if (changed) {
        emit configChanged(fullKey, value);
    }
}

QVariant ConfigManager::get(const QString& key, const QVariant& defaultValue) const
{
    return get(QString(), key, defaultValue);
}

QVariant ConfigManager::get(const QString& group, const QString& key, const QVariant& defaultValue) const
{
    QMutexLocker locker(&m_mutex);

    QString fullKey = makeKey(group, key);
    
    if (m_configData.contains(fullKey)) {
        return m_configData[fullKey];
    }
    
    return defaultValue;
}

bool ConfigManager::contains(const QString& key) const
{
    return contains(QString(), key);
}

bool ConfigManager::contains(const QString& group, const QString& key) const
{
    QMutexLocker locker(&m_mutex);
    return m_configData.contains(makeKey(group, key));
}

void ConfigManager::remove(const QString& key)
{
    remove(QString(), key);
}

void ConfigManager::remove(const QString& group, const QString& key)
{
    QMutexLocker locker(&m_mutex);
    
    QString fullKey = makeKey(group, key);
    m_configData.remove(fullKey);
    m_modified.storeRelaxed(true);
    
    if (m_settings) {
        m_settings->remove(fullKey);
    }
}

void ConfigManager::clear()
{
    QMutexLocker locker(&m_mutex);
    
    m_configData.clear();
    m_modified.storeRelaxed(true);
    
    if (m_settings) {
        m_settings->clear();
    }
}

QStringList ConfigManager::allKeys() const
{
    return allKeys(QString());
}

QStringList ConfigManager::allKeys(const QString& group) const
{
    QMutexLocker locker(&m_mutex);
    
    QStringList keys;
    QString prefix = group.isEmpty() ? QString() : group + "/";
    
    for (auto it = m_configData.begin(); it != m_configData.end(); ++it) {
        if (it.key().startsWith(prefix)) {
            keys.append(it.key().mid(prefix.length()));
        }
    }
    
    return keys;
}

QStringList ConfigManager::childGroups() const
{
    QMutexLocker locker(&m_mutex);
    
    QSet<QString> groups;
    
    for (const QString& key : m_configData.keys()) {
        if (key.contains('/')) {
            groups.insert(key.split('/').first());
        }
    }
    
    return groups.values();
}

void ConfigManager::beginGroup(const QString& group)
{
    QMutexLocker locker(&m_mutex);
    m_currentGroup = group;
}

void ConfigManager::endGroup()
{
    QMutexLocker locker(&m_mutex);
    m_currentGroup.clear();
}

QString ConfigManager::currentGroup() const
{
    QMutexLocker locker(&m_mutex);
    return m_currentGroup;
}

void ConfigManager::enableAutoReload(bool enabled)
{
    m_autoReload.storeRelaxed(enabled);
}

void ConfigManager::reload()
{
    if (m_filePath.isEmpty()) {
        return;
    }
    
    load(m_filePath);
    emit configReloaded();
}

QString ConfigManager::makeKey(const QString& group, const QString& key) const
{
    if (group.isEmpty()) {
        return m_currentGroup.isEmpty() ? key : m_currentGroup + "/" + key;
    }
    return group + "/" + key;
}

void ConfigManager::setupFileWatcher(const QString& filePath)
{
    if (m_fileWatcher) {
        m_fileWatcher->removePaths(m_fileWatcher->directories());
        delete m_fileWatcher;
    }

    m_fileWatcher = new QFileSystemWatcher(this);
    m_fileWatcher->addPath(QFileInfo(filePath).absolutePath());

    connect(m_fileWatcher, &QFileSystemWatcher::directoryChanged,
            this, [this](const QString& path) {
        Q_UNUSED(path);
        if (m_autoReload.loadRelaxed()) {
            reload();
        }
    });
}

void ConfigManager::onFileChanged(const QString& path)
{
    Q_UNUSED(path);
    if (m_autoReload.loadRelaxed()) {
        reload();
    }
}
