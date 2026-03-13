#include "MainWindow.h"
#include "ui_MainWindow.h"
#include <QApplication>
#include <QCloseEvent>
#include <QMessageBox>
#include <QMenuBar>
#include <QStatusBar>
#include <QToolBar>
#include <QDebug>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
    , m_ui(new Ui::MainWindow)
    , m_trayIcon(nullptr)
    , m_trayMenu(nullptr)
{
    m_ui->setupUi(this);
    
    setWindowTitle("Qt6 Industrial Framework");
    setMinimumSize(1024, 768);
}

MainWindow::~MainWindow()
{
    saveSettings();
    delete m_ui;
}

void MainWindow::initialize()
{
    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    setupTrayIcon();
    loadSettings();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    if (m_trayIcon && m_trayIcon->isVisible()) {
        hide();
        event->ignore();
    } else {
        saveSettings();
        event->accept();
    }
}

void MainWindow::onTrayIconActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::DoubleClick) {
        showNormal();
        activateWindow();
    }
}

void MainWindow::onAboutTriggered()
{
    QMessageBox::about(this, "About",
        "Qt6 Industrial Framework v1.0.0\n\n"
        "A high-performance multi-threaded SCADA framework\n"
        "based on Qt6 and CMake.");
}

void MainWindow::onExitTriggered()
{
    qApp->quit();
}

void MainWindow::setupMenuBar()
{
    m_fileMenu = menuBar()->addMenu("&File");
    m_fileMenu->addAction("&Exit", this, &MainWindow::onExitTriggered, QKeySequence::Quit);

    m_toolsMenu = menuBar()->addMenu("&Tools");
    
    m_helpMenu = menuBar()->addMenu("&Help");
    m_helpMenu->addAction("&About", this, &MainWindow::onAboutTriggered);
}

void MainWindow::setupToolBar()
{
    QToolBar* toolBar = addToolBar("Main Toolbar");
    toolBar->setMovable(false);
}

void MainWindow::setupStatusBar()
{
    statusBar()->showMessage("Ready");
}

void MainWindow::setupTrayIcon()
{
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }

    m_trayMenu = new QMenu(this);
    m_trayMenu->addAction("Show", this, [this]() {
        showNormal();
        activateWindow();
    });
    m_trayMenu->addSeparator();
    m_trayMenu->addAction("Exit", this, &MainWindow::onExitTriggered);

    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setContextMenu(m_trayMenu);
    m_trayIcon->setToolTip("Qt6 Industrial Framework");
    
    connect(m_trayIcon, &QSystemTrayIcon::activated,
            this, &MainWindow::onTrayIconActivated);
    
    m_trayIcon->show();
}

void MainWindow::loadSettings()
{
}

void MainWindow::saveSettings()
{
}
