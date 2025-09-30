#pragma once

#include "common/types.h"
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>
#include <QFile>
#include <functional>

namespace SpinUpVM {

class DistroManager : public QObject {
    Q_OBJECT

public:
    explicit DistroManager(QObject* parent = nullptr);
    ~DistroManager();

    std::vector<DistroInfo> getAvailableDistros() const;
    std::vector<DistroInfo> getDownloadedDistros() const;

    void downloadDistro(const std::string& distro_id);
    void cancelDownload(const std::string& distro_id);
    void deleteDistro(const std::string& distro_id);

    DownloadProgress getDownloadProgress(const std::string& distro_id) const;
    bool isDistroDownloaded(const std::string& distro_id) const;

    void refreshDistroList();
    void loadDistroDatabase();

signals:
    void downloadStarted(const QString& distroId);
    void downloadProgress(const QString& distroId, double progress, double speed);
    void downloadCompleted(const QString& distroId);
    void downloadFailed(const QString& distroId, const QString& error);
    void distroListUpdated();

private slots:
    void onDownloadProgress(qint64 received, qint64 total);
    void onDownloadFinished();
    void onDownloadError(QNetworkReply::NetworkError error);

private:
    struct DownloadJob {
        std::string distro_id;
        QNetworkReply* reply;
        QFile* file;
        DownloadProgress progress;
        QTimer* speed_timer;
        qint64 last_received;
    };

    void initializeDistroDatabase();
    bool verifyChecksum(const std::string& file_path, const std::string& expected_checksum,
                       const std::string& checksum_type);
    std::string calculateChecksum(const std::string& file_path, const std::string& type);
    void updateDownloadSpeed(DownloadJob* job);
    std::string formatTimeRemaining(double seconds) const;
    void scanExistingDownloads();

    QNetworkAccessManager* m_network_manager;
    std::unordered_map<std::string, DistroInfo> m_distros;
    std::unordered_map<std::string, std::unique_ptr<DownloadJob>> m_active_downloads;
    std::string m_download_directory;
};

}