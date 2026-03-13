#pragma once

#include <QMainWindow>
#include <QSystemTrayIcon>
#include <QMenu>

namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

    void initialize();

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onTrayIconActivated(QSystemTrayIcon::ActivationReason reason);
    void onAboutTriggered();
    void onExitTriggered();

private:
    void setupUi();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupTrayIcon();
    void loadSettings();
    void saveSettings();

    Ui::MainWindow* m_ui;
    QSystemTrayIcon* m_trayIcon;
    QMenu* m_trayMenu;
    QMenu* m_fileMenu;
    QMenu* m_toolsMenu;
    QMenu* m_helpMenu;
};
