#include "gui/main_window.h"
#include "gui/vm_list_widget.h"
#include "gui/vm_creation_dialog.h"
#include "gui/resource_monitor.h"
#include "gui/download_progress_dialog.h"
#include <QApplication>
#include <QMessageBox>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QCloseEvent>
#include <QInputDialog>

namespace SpinUpVM {

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_vm_manager(new VMManager(this))
    , m_resource_manager(new ResourceManager(this))
    , m_distro_manager(new DistroManager(this))
    , m_creation_dialog(nullptr)
{
    setWindowTitle("SpinUp VM - Virtual Machine Manager");
    setMinimumSize(1400, 900);
    resize(1600, 1000);
    setStyleSheet(R"(
        QMainWindow {
            background-color: #2b2b2b;
            color: #ffffff;
        }
        QMenuBar {
            background-color: #3c3c3c;
            color: #ffffff;
            border-bottom: 1px solid #555;
            padding: 4px;
        }
        QMenuBar::item {
            background-color: transparent;
            padding: 8px 12px;
            border-radius: 4px;
        }
        QMenuBar::item:selected {
            background-color: #0078d4;
        }
        QToolBar {
            background-color: #3c3c3c;
            border: none;
            spacing: 8px;
            padding: 8px;
        }
        QToolButton {
            background-color: #404040;
            border: 1px solid #555;
            border-radius: 6px;
            padding: 8px 16px;
            color: #ffffff;
            font-weight: bold;
        }
        QToolButton:hover {
            background-color: #0078d4;
            border-color: #106ebe;
        }
        QToolButton:pressed {
            background-color: #005a9e;
        }
        QStatusBar {
            background-color: #3c3c3c;
            color: #ffffff;
            border-top: 1px solid #555;
        }
        QSplitter::handle {
            background-color: #555;
            width: 2px;
        }
        QSplitter::handle:hover {
            background-color: #0078d4;
        }
    )");

    createActions();
    createMenus();
    createToolBars();
    createStatusBar();
    createCentralWidget();

    connect(m_vm_manager, &VMManager::vmStateChanged,
            this, &MainWindow::onVMStateChanged);
    connect(m_resource_manager, &ResourceManager::resourcesUpdated,
            this, &MainWindow::onResourcesUpdated);
    connect(m_distro_manager, &DistroManager::downloadProgress,
            this, &MainWindow::onDownloadProgress);

    m_resource_manager->startMonitoring();
    updateActions();
    updateStatusBar();
}

MainWindow::~MainWindow() {
    m_resource_manager->stopMonitoring();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    auto running_vms = m_vm_manager->getRunningVMs();
    if (!running_vms.empty()) {
        int ret = QMessageBox::question(this, "Running VMs",
                                      QString("There are %1 running VMs. Stop them before closing?")
                                      .arg(running_vms.size()),
                                      QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);

        if (ret == QMessageBox::Cancel) {
            event->ignore();
            return;
        } else if (ret == QMessageBox::Yes) {
            for (auto* vm : running_vms) {
                m_vm_manager->stopVM(vm->getId());
            }
        }
    }

    event->accept();
}

void MainWindow::createActions() {
    m_new_vm_action = new QAction("&New VM", this);
    m_new_vm_action->setShortcut(QKeySequence::New);
    m_new_vm_action->setStatusTip("Create a new virtual machine");
    connect(m_new_vm_action, &QAction::triggered, this, &MainWindow::newVM);

    m_delete_vm_action = new QAction("&Delete VM", this);
    m_delete_vm_action->setShortcut(QKeySequence::Delete);
    m_delete_vm_action->setStatusTip("Delete the selected virtual machine");
    connect(m_delete_vm_action, &QAction::triggered, this, &MainWindow::deleteVM);

    m_start_vm_action = new QAction("&Start VM", this);
    m_start_vm_action->setStatusTip("Start the selected virtual machine");
    connect(m_start_vm_action, &QAction::triggered, this, &MainWindow::startVM);

    m_stop_vm_action = new QAction("S&top VM", this);
    m_stop_vm_action->setStatusTip("Stop the selected virtual machine");
    connect(m_stop_vm_action, &QAction::triggered, this, &MainWindow::stopVM);

    m_pause_vm_action = new QAction("&Pause VM", this);
    m_pause_vm_action->setStatusTip("Pause the selected virtual machine");
    connect(m_pause_vm_action, &QAction::triggered, this, &MainWindow::pauseVM);

    m_resume_vm_action = new QAction("&Resume VM", this);
    m_resume_vm_action->setStatusTip("Resume the selected virtual machine");
    connect(m_resume_vm_action, &QAction::triggered, this, &MainWindow::resumeVM);

    m_download_distro_action = new QAction("&Download Distro", this);
    m_download_distro_action->setStatusTip("Download a Linux distribution");
    connect(m_download_distro_action, &QAction::triggered, this, &MainWindow::downloadDistro);

    m_refresh_distros_action = new QAction("&Refresh Distros", this);
    m_refresh_distros_action->setStatusTip("Refresh available distributions list");
    connect(m_refresh_distros_action, &QAction::triggered, this, &MainWindow::refreshDistros);

    m_exit_action = new QAction("E&xit", this);
    m_exit_action->setShortcut(QKeySequence::Quit);
    m_exit_action->setStatusTip("Exit the application");
    connect(m_exit_action, &QAction::triggered, this, &QWidget::close);

    m_about_action = new QAction("&About", this);
    m_about_action->setStatusTip("Show information about SpinUp VM");
    connect(m_about_action, &QAction::triggered, this, &MainWindow::showAbout);
}

void MainWindow::createMenus() {
    m_file_menu = menuBar()->addMenu("&File");
    m_file_menu->addAction(m_new_vm_action);
    m_file_menu->addSeparator();
    m_file_menu->addAction(m_exit_action);

    m_vm_menu = menuBar()->addMenu("&VM");
    m_vm_menu->addAction(m_start_vm_action);
    m_vm_menu->addAction(m_stop_vm_action);
    m_vm_menu->addAction(m_pause_vm_action);
    m_vm_menu->addAction(m_resume_vm_action);
    m_vm_menu->addSeparator();
    m_vm_menu->addAction(m_delete_vm_action);

    m_distro_menu = menuBar()->addMenu("&Distros");
    m_distro_menu->addAction(m_download_distro_action);
    m_distro_menu->addAction(m_refresh_distros_action);

    m_help_menu = menuBar()->addMenu("&Help");
    m_help_menu->addAction(m_about_action);
}

void MainWindow::createToolBars() {
    m_main_toolbar = addToolBar("Main");
    m_main_toolbar->addAction(m_new_vm_action);
    m_main_toolbar->addSeparator();
    m_main_toolbar->addAction(m_start_vm_action);
    m_main_toolbar->addAction(m_stop_vm_action);
    m_main_toolbar->addAction(m_pause_vm_action);
    m_main_toolbar->addAction(m_resume_vm_action);
    m_main_toolbar->addSeparator();
    m_main_toolbar->addAction(m_delete_vm_action);
}

void MainWindow::createStatusBar() {
    m_status_label = new QLabel("Ready");
    statusBar()->addWidget(m_status_label);

    m_download_progress = new QProgressBar();
    m_download_progress->setVisible(false);
    statusBar()->addPermanentWidget(m_download_progress);

    m_resource_label = new QLabel();
    statusBar()->addPermanentWidget(m_resource_label);
}

void MainWindow::createCentralWidget() {
    m_main_splitter = new QSplitter(Qt::Horizontal, this);

    m_vm_list = new VMListWidget(m_vm_manager, this);
    connect(m_vm_list, &VMListWidget::selectionChanged,
            this, &MainWindow::onVMSelectionChanged);

    m_resource_monitor = new ResourceMonitor(m_resource_manager, this);

    m_main_splitter->addWidget(m_vm_list);
    m_main_splitter->addWidget(m_resource_monitor);
    m_main_splitter->setSizes({800, 400});

    setCentralWidget(m_main_splitter);
}

void MainWindow::newVM() {
    if (!m_creation_dialog) {
        m_creation_dialog = new VMCreationDialog(m_vm_manager, m_distro_manager,
                                               m_resource_manager, this);
    }

    if (m_creation_dialog->exec() == QDialog::Accepted) {
        m_vm_list->refreshVMList();
        updateActions();
    }
}

void MainWindow::deleteVM() {
    auto selected_vm = m_vm_list->getSelectedVM();
    if (!selected_vm) return;

    int ret = QMessageBox::question(this, "Delete VM",
                                  QString("Are you sure you want to delete VM '%1'?")
                                  .arg(QString::fromStdString(selected_vm->getName())),
                                  QMessageBox::Yes | QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        if (m_vm_manager->deleteVM(selected_vm->getId())) {
            m_vm_list->refreshVMList();
            updateActions();
        }
    }
}

void MainWindow::startVM() {
    auto selected_vm = m_vm_list->getSelectedVM();
    if (selected_vm) {
        m_vm_manager->startVM(selected_vm->getId());
    }
}

void MainWindow::stopVM() {
    auto selected_vm = m_vm_list->getSelectedVM();
    if (selected_vm) {
        m_vm_manager->stopVM(selected_vm->getId());
    }
}

void MainWindow::pauseVM() {
    auto selected_vm = m_vm_list->getSelectedVM();
    if (selected_vm) {
        m_vm_manager->pauseVM(selected_vm->getId());
    }
}

void MainWindow::resumeVM() {
    auto selected_vm = m_vm_list->getSelectedVM();
    if (selected_vm) {
        m_vm_manager->resumeVM(selected_vm->getId());
    }
}

void MainWindow::downloadDistro() {
    auto distros = m_distro_manager->getAvailableDistros();
    if (distros.empty()) {
        QMessageBox::information(this, "No Distros Available",
                               "No Linux distributions are available for download.");
        return;
    }

    // Create list of distro names for selection
    QStringList distroNames;
    QStringList distroIds;

    for (const auto& distro : distros) {
        if (!distro.is_downloaded) {
            QString displayName = QString("%1 %2 (%3 MB)")
                                .arg(QString::fromStdString(distro.name))
                                .arg(QString::fromStdString(distro.version))
                                .arg(distro.iso_size_mb);
            distroNames << displayName;

            // Generate distro ID (simplified)
            QString id = QString::fromStdString(distro.name).replace(" ", "-").toLower() + "-" +
                        QString::fromStdString(distro.version).replace(" ", "-").toLower();
            distroIds << id;
        }
    }

    if (distroNames.isEmpty()) {
        QMessageBox::information(this, "All Distros Downloaded",
                               "All available Linux distributions have already been downloaded.");
        return;
    }

    bool ok;
    QString selectedDistro = QInputDialog::getItem(this, "Select Linux Distribution",
                                                  "Choose a distribution to download:",
                                                  distroNames, 0, false, &ok);

    if (ok && !selectedDistro.isEmpty()) {
        int index = distroNames.indexOf(selectedDistro);
        if (index >= 0 && index < distroIds.size()) {
            QString distroId = distroIds[index];

            // Show download progress dialog
            auto* progressDialog = new DownloadProgressDialog(m_distro_manager, distroId, this);
            progressDialog->exec();
            delete progressDialog;
        }
    }
}

void MainWindow::refreshDistros() {
    m_distro_manager->refreshDistroList();
}

void MainWindow::showAbout() {
    QMessageBox::about(this, "About SpinUp VM",
                      "SpinUp VM v1.0\n\n"
                      "A modern virtual machine management platform\n"
                      "Built with C++ and Qt");
}

void MainWindow::onVMSelectionChanged() {
    updateActions();
}

void MainWindow::onVMStateChanged(const QString& vmId, VMState newState, VMState oldState) {
    Q_UNUSED(vmId)
    Q_UNUSED(oldState)

    m_vm_list->refreshVMList();
    updateActions();

    QString stateText;
    switch (newState) {
        case VMState::RUNNING: stateText = "running"; break;
        case VMState::STOPPED: stateText = "stopped"; break;
        case VMState::PAUSED: stateText = "paused"; break;
        case VMState::CREATING: stateText = "creating"; break;
        case VMState::DELETING: stateText = "deleting"; break;
        case VMState::ERROR: stateText = "error"; break;
    }

    m_status_label->setText(QString("VM %1").arg(stateText));
}

void MainWindow::onResourcesUpdated(const SystemResources& total, const SystemResources& available) {
    Q_UNUSED(total)

    m_resource_label->setText(
        QString("RAM: %1 GB | Storage: %2 GB | CPU: %3 cores")
        .arg(available.available_ram_mb / 1024.0, 0, 'f', 1)
        .arg(available.available_storage_gb)
        .arg(available.available_cpu_cores)
    );
}

void MainWindow::onDownloadProgress(const QString& distroId, double progress, double speed) {
    if (progress >= 100.0) {
        m_download_progress->setVisible(false);
        m_status_label->setText("Ready");
    } else {
        m_download_progress->setVisible(true);
        m_download_progress->setValue(static_cast<int>(progress));

        // Format download info with speed and distro name
        QString speedText;
        if (speed >= 1024) {
            speedText = QString("%1 MB/s").arg(speed / 1024.0, 0, 'f', 1);
        } else {
            speedText = QString("%1 KB/s").arg(speed, 0, 'f', 0);
        }

        // Calculate ETA if speed > 0
        QString etaText;
        if (speed > 0) {
            auto distros = m_distro_manager->getAvailableDistros();
            for (const auto& distro : distros) {
                QString distroKey = QString::fromStdString(distro.name).replace(" ", "_") + "_" +
                                  QString::fromStdString(distro.version).replace(" ", "_");
                if (distroId.contains(distroKey, Qt::CaseInsensitive)) {
                    double remainingMB = (distro.iso_size_mb * (100.0 - progress)) / 100.0;
                    double etaSeconds = (remainingMB * 1024.0) / speed;

                    if (etaSeconds < 60) {
                        etaText = QString(" • ETA: %1s").arg(static_cast<int>(etaSeconds));
                    } else if (etaSeconds < 3600) {
                        etaText = QString(" • ETA: %1m").arg(static_cast<int>(etaSeconds / 60));
                    } else {
                        int hours = static_cast<int>(etaSeconds / 3600);
                        int minutes = static_cast<int>((etaSeconds - hours * 3600) / 60);
                        etaText = QString(" • ETA: %1h %2m").arg(hours).arg(minutes);
                    }
                    break;
                }
            }
        }

        m_status_label->setText(QString("Downloading %1: %2% • %3%4")
                               .arg(distroId)
                               .arg(progress, 0, 'f', 1)
                               .arg(speedText)
                               .arg(etaText));
    }
}

void MainWindow::updateActions() {
    auto selected_vm = m_vm_list->getSelectedVM();
    bool has_selection = selected_vm != nullptr;
    bool is_running = has_selection && selected_vm->isRunning();
    bool is_stopped = has_selection && selected_vm->isStopped();
    bool is_paused = has_selection && selected_vm->isPaused();

    m_delete_vm_action->setEnabled(has_selection && !is_running);
    m_start_vm_action->setEnabled(is_stopped);
    m_stop_vm_action->setEnabled(is_running || is_paused);
    m_pause_vm_action->setEnabled(is_running);
    m_resume_vm_action->setEnabled(is_paused);
}

void MainWindow::updateStatusBar() {
    auto all_vms = m_vm_manager->getAllVMs();
    auto running_vms = m_vm_manager->getRunningVMs();

    m_status_label->setText(
        QString("Total VMs: %1 | Running: %2")
        .arg(all_vms.size())
        .arg(running_vms.size())
    );
}

}