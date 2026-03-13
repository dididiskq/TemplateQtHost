#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QDebug>
#include <QDir>
#include <QStyleFactory>

#include "../ui/SerialTool/SerialTool.h"
#include "../src/core/ThreadManager/ThreadManager.h"
#include "../src/logger/LogManager.h"
#include "../src/config/ConfigManager.h"
#include "../src/core/EventBus/EventBus.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("Qt6 Industrial Framework");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Industrial");
    app.setStyle(QStyleFactory::create("Fusion"));

    QCommandLineParser parser;
    parser.setApplicationDescription("Qt6 Industrial Framework - High Performance SCADA System");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption configOption(QStringList() << "c" << "config",
                                    "Use alternative config file", "file", "config.ini");
    parser.addOption(configOption);

    QCommandLineOption logLevelOption(QStringList() << "l" << "loglevel",
                                      "Set log level (trace/debug/info/warning/error/fatal)", "level", "debug");
    parser.addOption(logLevelOption);

    parser.process(app);

    QString configFile = parser.value(configOption);
    if (configFile.isEmpty())
    {
        configFile = "config.ini";
    }

    QString logLevelStr = parser.value(logLevelOption);
    LogLevel logLevel = LogManager::stringToLevel(logLevelStr);

    qDebug() << "Starting Qt6 Industrial Framework...";
    qDebug() << "Config file:" << configFile;
    qDebug() << "Log level:" << LogManager::levelToString(logLevel);

    QString logDirectory = QDir::currentPath() + "/logs";
    QDir().mkpath(logDirectory);

    LogManager* logger = LogManager::instance();
    logger->initialize(logDirectory, logLevel);

    logger->info("Application starting");
    logger->debug("Starting Modbus RTU Serial Tool");

    ConfigManager* config = ConfigManager::instance();
    if (QFile::exists(configFile))
    {
        config->load(configFile);
    }

    ThreadManager* threadMgr = ThreadManager::instance();
    threadMgr->initialize();

    logger->info("Core modules initialized");

    SerialTool window;
    window.initialize();
    window.show();

    logger->info("Modbus RTU Serial Tool started successfully");

    int result = app.exec();

    logger->info("Application shutting down");

    threadMgr->shutdown();
    logger->shutdown();

    qDebug() << "Application exited with code:" << result;

    return result;
}
