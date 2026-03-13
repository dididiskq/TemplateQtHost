#include <QTest>
#include <QFile>
#include <QDir>
#include "ConfigManager.h"

class TestConfigManager : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_config = ConfigManager::instance();
        m_testConfigPath = "test_config.ini";
        
        m_config->clear();
    }

    void cleanupTestCase()
    {
        QFile::remove(m_testConfigPath);
    }

    void testSetValue()
    {
        m_config->set("key1", "value1");
        QCOMPARE(m_config->get("key1").toString(), QString("value1"));
        
        m_config->set("Group1", "key2", 42);
        QCOMPARE(m_config->get("Group1", "key2", QVariant()).toInt(), 42);
    }

    void testDefaultValue()
    {
        QVariant value = m_config->get("nonexistent", QVariant("default"));
        QCOMPARE(value.toString(), QString("default"));
    }

    void testContains()
    {
        m_config->set("testkey", "testvalue");
        QVERIFY(m_config->contains("testkey"));
        QVERIFY(!m_config->contains("nonexistent"));
    }

    void testSaveLoad()
    {
        m_config->set("app/name", "TestApp");
        m_config->set("app/version", 1.0);
        m_config->set("app/enabled", true);
        
        bool saved = m_config->save(m_testConfigPath);
        QVERIFY(saved);
        
        ConfigManager config2;
        bool loaded = config2.load(m_testConfigPath);
        QVERIFY(loaded);
        
        QCOMPARE(config2.get("app/name").toString(), QString("TestApp"));
        QCOMPARE(config2.get("app/version").toDouble(), 1.0);
        QCOMPARE(config2.get("app/enabled").toBool(), true);
    }

    void testRemove()
    {
        m_config->set("toRemove", "value");
        QVERIFY(m_config->contains("toRemove"));
        
        m_config->remove("toRemove");
        QVERIFY(!m_config->contains("toRemove"));
    }

private:
    ConfigManager* m_config;
    QString m_testConfigPath;
};

QTEST_MAIN(TestConfigManager)
#include "test_configmanager.moc"
