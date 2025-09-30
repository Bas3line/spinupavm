#pragma once

#include "core/vm_manager.h"
#include "core/resource_manager.h"
#include "core/distro_manager.h"
#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QToolBar>
#include <QStatusBar>
#include <QProgressBar>
#include <QLabel>
#include <QSplitter>

QT_BEGIN_NAMESPACE
class QAction;
class QMenu;
class QListWidget;
class QStackedWidget;
QT_END_NAMESPACE

namespace SpinUpVM {

class VMListWidget;
class VMCreationDialog;
class ResourceMonitor;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void newVM();
    void deleteVM();
    void startVM();
    void stopVM();
    void pauseVM();
    void resumeVM();
    void downloadDistro();
    void refreshDistros();
    void showAbout();
    void onVMSelectionChanged();
    void onVMStateChanged(const QString& vmId, VMState newState, VMState oldState);
    void onResourcesUpdated(const SystemResources& total, const SystemResources& available);
    void onDownloadProgress(const QString& distroId, double progress, double speed);

private:
    void createActions();
    void createMenus();
    void createToolBars();
    void createStatusBar();
    void createCentralWidget();
    void updateActions();
    void updateStatusBar();

    VMManager* m_vm_manager;
    ResourceManager* m_resource_manager;
    DistroManager* m_distro_manager;

    QMenu* m_file_menu;
    QMenu* m_vm_menu;
    QMenu* m_distro_menu;
    QMenu* m_help_menu;

    QToolBar* m_main_toolbar;

    QAction* m_new_vm_action;
    QAction* m_delete_vm_action;
    QAction* m_start_vm_action;
    QAction* m_stop_vm_action;
    QAction* m_pause_vm_action;
    QAction* m_resume_vm_action;
    QAction* m_download_distro_action;
    QAction* m_refresh_distros_action;
    QAction* m_exit_action;
    QAction* m_about_action;

    QSplitter* m_main_splitter;
    VMListWidget* m_vm_list;
    ResourceMonitor* m_resource_monitor;

    QLabel* m_status_label;
    QLabel* m_resource_label;
    QProgressBar* m_download_progress;

    VMCreationDialog* m_creation_dialog;
};

}