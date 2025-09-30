#pragma once

#include <QDialog>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>
#include <QTimer>

namespace SpinUpVM {

class DistroManager;

class DownloadProgressDialog : public QDialog {
    Q_OBJECT

public:
    explicit DownloadProgressDialog(DistroManager* distro_manager, const QString& distroId, QWidget* parent = nullptr);

private slots:
    void updateProgress();
    void onDownloadProgress(const QString& distroId, double progress, double speed);
    void onDownloadCompleted(const QString& distroId);
    void onDownloadFailed(const QString& distroId, const QString& error);
    void cancelDownload();

private:
    void setupUI();

    DistroManager* m_distro_manager;
    QString m_distro_id;

    QLabel* m_status_label;
    QLabel* m_distro_label;
    QLabel* m_progress_label;
    QLabel* m_speed_label;
    QLabel* m_eta_label;
    QProgressBar* m_progress_bar;
    QPushButton* m_cancel_button;
    QPushButton* m_close_button;

    QTimer* m_update_timer;
    bool m_download_completed;
};

}