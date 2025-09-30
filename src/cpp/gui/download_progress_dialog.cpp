#include "gui/download_progress_dialog.h"
#include "core/distro_manager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>
#include <QMessageBox>

namespace SpinUpVM {

DownloadProgressDialog::DownloadProgressDialog(DistroManager* distro_manager, const QString& distroId, QWidget* parent)
    : QDialog(parent)
    , m_distro_manager(distro_manager)
    , m_distro_id(distroId)
    , m_update_timer(new QTimer(this))
    , m_download_completed(false)
{
    setWindowTitle("Download Progress");
    setModal(true);
    setFixedSize(500, 300);

    setupUI();

    // Connect to distro manager signals
    connect(m_distro_manager, &DistroManager::downloadProgress,
            this, &DownloadProgressDialog::onDownloadProgress);
    connect(m_distro_manager, &DistroManager::downloadCompleted,
            this, &DownloadProgressDialog::onDownloadCompleted);
    connect(m_distro_manager, &DistroManager::downloadFailed,
            this, &DownloadProgressDialog::onDownloadFailed);

    // Setup update timer
    connect(m_update_timer, &QTimer::timeout, this, &DownloadProgressDialog::updateProgress);
    m_update_timer->start(1000); // Update every second

    // Start the download
    m_distro_manager->downloadDistro(distroId.toStdString());
}

void DownloadProgressDialog::setupUI() {
    setStyleSheet(R"(
        QDialog {
            background-color: #2b2b2b;
            color: #ffffff;
        }
        QLabel {
            color: #ffffff;
            font-size: 13px;
            padding: 4px;
        }
        QProgressBar {
            border: 2px solid #555;
            border-radius: 8px;
            text-align: center;
            background-color: #2b2b2b;
            height: 25px;
            font-weight: bold;
        }
        QProgressBar::chunk {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                      stop:0 #00d4aa, stop:0.5 #0078d4, stop:1 #7b68ee);
            border-radius: 6px;
        }
        QPushButton {
            background-color: #0078d4;
            color: #ffffff;
            border: none;
            padding: 8px 16px;
            border-radius: 6px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #106ebe;
        }
        QPushButton:pressed {
            background-color: #005a9e;
        }
    )");

    auto* main_layout = new QVBoxLayout(this);

    // Distro info
    m_distro_label = new QLabel(QString("Downloading: %1").arg(m_distro_id));
    m_distro_label->setStyleSheet("font-size: 16px; font-weight: bold; color: #0078d4;");
    main_layout->addWidget(m_distro_label);

    main_layout->addSpacing(10);

    // Status
    m_status_label = new QLabel("Initializing download...");
    main_layout->addWidget(m_status_label);

    // Progress bar
    m_progress_bar = new QProgressBar();
    m_progress_bar->setRange(0, 100);
    m_progress_bar->setValue(0);
    main_layout->addWidget(m_progress_bar);

    // Progress details
    m_progress_label = new QLabel("0%");
    main_layout->addWidget(m_progress_label);

    m_speed_label = new QLabel("Speed: calculating...");
    main_layout->addWidget(m_speed_label);

    m_eta_label = new QLabel("ETA: calculating...");
    main_layout->addWidget(m_eta_label);

    main_layout->addSpacing(20);

    // Buttons
    auto* button_layout = new QHBoxLayout();

    m_cancel_button = new QPushButton("Cancel");
    connect(m_cancel_button, &QPushButton::clicked, this, &DownloadProgressDialog::cancelDownload);
    button_layout->addWidget(m_cancel_button);

    button_layout->addStretch();

    m_close_button = new QPushButton("Close");
    m_close_button->setEnabled(false);
    connect(m_close_button, &QPushButton::clicked, this, &QDialog::accept);
    button_layout->addWidget(m_close_button);

    main_layout->addLayout(button_layout);
}

void DownloadProgressDialog::updateProgress() {
    if (m_download_completed) {
        m_update_timer->stop();
        return;
    }

    // Get current progress from distro manager
    auto progress = m_distro_manager->getDownloadProgress(m_distro_id.toStdString());

    if (progress.state == DownloadState::DOWNLOADING) {
        m_progress_bar->setValue(static_cast<int>(progress.progress_percent));
        m_progress_label->setText(QString("%1%").arg(progress.progress_percent, 0, 'f', 1));

        if (progress.download_speed_kbps > 0) {
            QString speedText;
            if (progress.download_speed_kbps >= 1024) {
                speedText = QString("%1 MB/s").arg(progress.download_speed_kbps / 1024.0, 0, 'f', 1);
            } else {
                speedText = QString("%1 KB/s").arg(progress.download_speed_kbps, 0, 'f', 0);
            }
            m_speed_label->setText(QString("Speed: %1").arg(speedText));
        }

        if (!progress.estimated_time_remaining.empty()) {
            m_eta_label->setText(QString("ETA: %1").arg(QString::fromStdString(progress.estimated_time_remaining)));
        }
    }
}

void DownloadProgressDialog::onDownloadProgress(const QString& distroId, double progress, double speed) {
    if (distroId != m_distro_id) return;

    m_progress_bar->setValue(static_cast<int>(progress));
    m_progress_label->setText(QString("%1%").arg(progress, 0, 'f', 1));
    m_status_label->setText("Downloading...");

    QString speedText;
    if (speed >= 1024) {
        speedText = QString("%1 MB/s").arg(speed / 1024.0, 0, 'f', 1);
    } else {
        speedText = QString("%1 KB/s").arg(speed, 0, 'f', 0);
    }
    m_speed_label->setText(QString("Speed: %1").arg(speedText));
}

void DownloadProgressDialog::onDownloadCompleted(const QString& distroId) {
    if (distroId != m_distro_id) return;

    m_download_completed = true;
    m_update_timer->stop();

    m_progress_bar->setValue(100);
    m_progress_label->setText("100%");
    m_status_label->setText("✅ Download completed successfully!");
    m_speed_label->setText("Speed: -");
    m_eta_label->setText("ETA: -");

    m_cancel_button->setEnabled(false);
    m_close_button->setEnabled(true);
    m_close_button->setFocus();
}

void DownloadProgressDialog::onDownloadFailed(const QString& distroId, const QString& error) {
    if (distroId != m_distro_id) return;

    m_download_completed = true;
    m_update_timer->stop();

    m_status_label->setText(QString("❌ Download failed: %1").arg(error));
    m_speed_label->setText("Speed: -");
    m_eta_label->setText("ETA: -");

    m_cancel_button->setEnabled(false);
    m_close_button->setEnabled(true);
    m_close_button->setFocus();
}

void DownloadProgressDialog::cancelDownload() {
    int ret = QMessageBox::question(this, "Cancel Download",
                                  "Are you sure you want to cancel the download?",
                                  QMessageBox::Yes | QMessageBox::No,
                                  QMessageBox::No);

    if (ret == QMessageBox::Yes) {
        m_distro_manager->cancelDownload(m_distro_id.toStdString());
        reject();
    }
}

}