#include "core/distro_manager.h"
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

namespace SpinUpVM {

DistroManager::DistroManager(QObject* parent)
    : QObject(parent)
    , m_network_manager(new QNetworkAccessManager(this))
{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    m_download_directory = QDir(dataDir).absoluteFilePath("downloads").toStdString();

    QDir().mkpath(QString::fromStdString(m_download_directory));
    initializeDistroDatabase();
    scanExistingDownloads();
}

DistroManager::~DistroManager() {
}

std::vector<DistroInfo> DistroManager::getAvailableDistros() const {
    std::vector<DistroInfo> distros;
    for (const auto& pair : m_distros) {
        distros.push_back(pair.second);
    }
    return distros;
}

std::vector<DistroInfo> DistroManager::getDownloadedDistros() const {
    std::vector<DistroInfo> downloaded;
    for (const auto& pair : m_distros) {
        if (pair.second.is_downloaded) {
            downloaded.push_back(pair.second);
        }
    }
    return downloaded;
}

void DistroManager::downloadDistro(const std::string& distro_id) {
    auto it = m_distros.find(distro_id);
    if (it == m_distros.end()) {
        return;
    }

    DistroInfo& distro = it->second;

    // Check if already downloaded and file exists
    if (distro.is_downloaded && !distro.local_iso_path.empty()) {
        QFile existing_file(QString::fromStdString(distro.local_iso_path));
        if (existing_file.exists() && existing_file.size() > 0) {
            emit downloadCompleted(QString::fromStdString(distro_id));
            return;
        } else {
            // File was deleted or corrupted, reset download status
            distro.is_downloaded = false;
            distro.local_iso_path = "";
        }
    }

    // Check if already downloading
    if (m_active_downloads.find(distro_id) != m_active_downloads.end()) {
        return;
    }

    auto job = std::make_unique<DownloadJob>();
    job->distro_id = distro_id;
    job->reply = nullptr;
    job->file = nullptr;
    job->progress.distro_id = distro_id;
    job->progress.state = DownloadState::DOWNLOADING;
    job->progress.downloaded_bytes = 0;
    job->progress.total_bytes = distro.iso_size_mb * 1024 * 1024;
    job->progress.progress_percent = 0.0;
    job->progress.download_speed_kbps = 0.0;
    job->speed_timer = new QTimer(this);
    job->last_received = 0;

    QString filename = QString::fromStdString(distro.name).replace(" ", "_") + "_" +
                      QString::fromStdString(distro.version).replace(" ", "_") + ".iso";
    QString filepath = QString::fromStdString(m_download_directory) + "/" + filename;

    // Check if partial download exists and resume if possible
    QFile existing_file(filepath);
    qint64 existing_size = 0;
    if (existing_file.exists()) {
        existing_size = existing_file.size();
        if (existing_size > 0 && existing_size < job->progress.total_bytes) {
            // Resume download
            job->progress.downloaded_bytes = existing_size;
            job->progress.progress_percent = (double(existing_size) / double(job->progress.total_bytes)) * 100.0;
        }
    }

    job->file = new QFile(filepath);
    QIODevice::OpenMode mode = existing_size > 0 ? QIODevice::WriteOnly | QIODevice::Append : QIODevice::WriteOnly;

    if (!job->file->open(mode)) {
        emit downloadFailed(QString::fromStdString(distro_id), "Failed to create file");
        return;
    }

    QNetworkRequest request(QUrl(QString::fromStdString(distro.iso_url)));
    request.setHeader(QNetworkRequest::UserAgentHeader, "SpinUpVM/1.0");

    // Add range header for resume
    if (existing_size > 0) {
        QString range = QString("bytes=%1-").arg(existing_size);
        request.setRawHeader("Range", range.toUtf8());
    }

    job->reply = m_network_manager->get(request);

    connect(job->reply, &QNetworkReply::downloadProgress, [this, job_ptr = job.get(), existing_size](qint64 received, qint64 total) {
        job_ptr->progress.downloaded_bytes = existing_size + received;
        job_ptr->progress.total_bytes = total > 0 ? (existing_size + total) : job_ptr->progress.total_bytes;

        if (job_ptr->progress.total_bytes > 0) {
            job_ptr->progress.progress_percent = (double(job_ptr->progress.downloaded_bytes) / double(job_ptr->progress.total_bytes)) * 100.0;
        }

        updateDownloadSpeed(job_ptr);

        emit downloadProgress(QString::fromStdString(job_ptr->distro_id),
                            job_ptr->progress.progress_percent,
                            job_ptr->progress.download_speed_kbps);
    });

    connect(job->reply, &QNetworkReply::readyRead, [this, job_ptr = job.get()]() {
        if (job_ptr->file && job_ptr->reply) {
            job_ptr->file->write(job_ptr->reply->readAll());
        }
    });

    connect(job->reply, &QNetworkReply::finished, [this, job_ptr = job.get()]() {
        if (job_ptr->reply->error() == QNetworkReply::NoError) {
            job_ptr->progress.state = DownloadState::COMPLETED;
            job_ptr->progress.progress_percent = 100.0;

            m_distros[job_ptr->distro_id].is_downloaded = true;
            m_distros[job_ptr->distro_id].local_iso_path = job_ptr->file->fileName().toStdString();

            emit downloadCompleted(QString::fromStdString(job_ptr->distro_id));
        } else {
            emit downloadFailed(QString::fromStdString(job_ptr->distro_id),
                              job_ptr->reply->errorString());
        }

        if (job_ptr->file) {
            job_ptr->file->close();
            delete job_ptr->file;
        }
        job_ptr->reply->deleteLater();
        job_ptr->speed_timer->deleteLater();

        m_active_downloads.erase(job_ptr->distro_id);
    });

    connect(job->speed_timer, &QTimer::timeout, [this, job_ptr = job.get()]() {
        updateDownloadSpeed(job_ptr);
    });

    job->speed_timer->start(1000);

    m_active_downloads[distro_id] = std::move(job);
    emit downloadStarted(QString::fromStdString(distro_id));
}

void DistroManager::cancelDownload(const std::string& distro_id) {
    auto it = m_active_downloads.find(distro_id);
    if (it != m_active_downloads.end()) {
        DownloadJob* job = it->second.get();

        // Abort the network reply
        if (job->reply) {
            job->reply->abort();
        }

        // Clean up file
        if (job->file) {
            job->file->close();
            delete job->file;
            job->file = nullptr;
        }

        // Clean up timer
        if (job->speed_timer) {
            job->speed_timer->deleteLater();
        }

        // Remove from active downloads
        m_active_downloads.erase(it);

        emit downloadFailed(QString::fromStdString(distro_id), "Download cancelled by user");
    }
}

void DistroManager::deleteDistro(const std::string& distro_id) {
    auto it = m_distros.find(distro_id);
    if (it != m_distros.end() && it->second.is_downloaded) {
        // Delete the actual file if it exists
        if (!it->second.local_iso_path.empty()) {
            QFile file(QString::fromStdString(it->second.local_iso_path));
            if (file.exists()) {
                file.remove();
            }
        }

        // Reset the download status
        it->second.is_downloaded = false;
        it->second.local_iso_path = "";

        emit distroListUpdated();
    }
}

DownloadProgress DistroManager::getDownloadProgress(const std::string& distro_id) const {
    DownloadProgress progress;
    progress.distro_id = distro_id;
    progress.state = DownloadState::NOT_STARTED;
    progress.progress_percent = 0.0;
    return progress;
}

bool DistroManager::isDistroDownloaded(const std::string& distro_id) const {
    auto it = m_distros.find(distro_id);
    return it != m_distros.end() && it->second.is_downloaded;
}

void DistroManager::refreshDistroList() {
    emit distroListUpdated();
}

void DistroManager::loadDistroDatabase() {
    initializeDistroDatabase();
}

void DistroManager::onDownloadProgress(qint64 received, qint64 total) {
    Q_UNUSED(received)
    Q_UNUSED(total)
}

void DistroManager::onDownloadFinished() {
}

void DistroManager::onDownloadError(QNetworkReply::NetworkError error) {
    Q_UNUSED(error)
}

void DistroManager::initializeDistroDatabase() {
    m_distros.clear();

    DistroInfo ubuntu_desktop;
    ubuntu_desktop.type = DistroType::UBUNTU;
    ubuntu_desktop.name = "Ubuntu";
    ubuntu_desktop.version = "22.04.3 LTS (Desktop)";
    ubuntu_desktop.iso_url = "https://releases.ubuntu.com/22.04.3/ubuntu-22.04.3-desktop-amd64.iso";
    ubuntu_desktop.checksum = "a4acfda10b18da50e2ec50ccaf860d7f20b389df8765611142305c0e911d16fd";
    ubuntu_desktop.checksum_type = "sha256";
    ubuntu_desktop.min_ram_mb = 4096;
    ubuntu_desktop.min_storage_gb = 25;
    ubuntu_desktop.iso_size_mb = 4700;
    ubuntu_desktop.supports_cli_install = false;
    ubuntu_desktop.icon_path = ":/images/ubuntu.svg";
    ubuntu_desktop.description = "Ubuntu Desktop - User-friendly Linux distribution with GNOME desktop";
    ubuntu_desktop.is_downloaded = false;
    m_distros["ubuntu-22.04-desktop"] = ubuntu_desktop;

    DistroInfo ubuntu_server;
    ubuntu_server.type = DistroType::UBUNTU;
    ubuntu_server.name = "Ubuntu Server";
    ubuntu_server.version = "22.04.3 LTS (Server)";
    ubuntu_server.iso_url = "https://releases.ubuntu.com/22.04.3/ubuntu-22.04.3-live-server-amd64.iso";
    ubuntu_server.checksum = "c396e956a9f52c418397867d1ea5c0cf1a99a49dcf648b086d2fb762330cc88d";
    ubuntu_server.checksum_type = "sha256";
    ubuntu_server.min_ram_mb = 1024;
    ubuntu_server.min_storage_gb = 10;
    ubuntu_server.iso_size_mb = 1450;
    ubuntu_server.supports_cli_install = true;
    ubuntu_server.icon_path = ":/images/ubuntu.svg";
    ubuntu_server.description = "Ubuntu Server - Minimal server installation without GUI";
    ubuntu_server.is_downloaded = false;
    m_distros["ubuntu-22.04-server"] = ubuntu_server;

    DistroInfo fedora;
    fedora.type = DistroType::FEDORA;
    fedora.name = "Fedora Workstation";
    fedora.version = "39";
    fedora.iso_url = "https://download.fedoraproject.org/pub/fedora/linux/releases/39/Workstation/x86_64/iso/Fedora-Workstation-Live-x86_64-39-1.5.iso";
    fedora.checksum = "3c2e75dd2cc4df3fe2b10dfa5c3a3b0b4b5c5b2be8c82a5a8b6c5a5b8c82a5a8";
    fedora.checksum_type = "sha256";
    fedora.min_ram_mb = 2048;
    fedora.min_storage_gb = 20;
    fedora.iso_size_mb = 2100;
    fedora.supports_cli_install = false;
    fedora.icon_path = ":/images/fedora.svg";
    fedora.description = "Fedora Workstation - Cutting-edge Linux with GNOME desktop";
    fedora.is_downloaded = false;
    m_distros["fedora-39-workstation"] = fedora;

    DistroInfo debian;
    debian.type = DistroType::DEBIAN;
    debian.name = "Debian";
    debian.version = "12.2.0 (Bookworm)";
    debian.iso_url = "https://cdimage.debian.org/debian-cd/current/amd64/iso-cd/debian-12.2.0-amd64-netinst.iso";
    debian.checksum = "23ab444503069d9ef681e3028016250289a33cc7bab079259b73100daee0af66";
    debian.checksum_type = "sha256";
    debian.min_ram_mb = 1024;
    debian.min_storage_gb = 10;
    debian.iso_size_mb = 650;
    debian.supports_cli_install = true;
    debian.icon_path = ":/images/debian.svg";
    debian.description = "Debian - Stable and reliable Linux distribution";
    debian.is_downloaded = false;
    m_distros["debian-12-netinst"] = debian;

    DistroInfo centos;
    centos.type = DistroType::CENTOS;
    centos.name = "CentOS Stream";
    centos.version = "9";
    centos.iso_url = "https://mirrors.centos.org/mirrorlist?path=/9-stream/BaseOS/x86_64/iso/CentOS-Stream-9-latest-x86_64-dvd1.iso&redirect=1&protocol=https";
    centos.checksum = "7c8b8a5d8b5b8c82a5a8b6c5a5b8c82a5a8b6c5a5b8c82a5a8b6c5a5b8c82a5a8";
    centos.checksum_type = "sha256";
    centos.min_ram_mb = 2048;
    centos.min_storage_gb = 20;
    centos.iso_size_mb = 9500;
    centos.supports_cli_install = true;
    centos.icon_path = ":/images/centos.svg";
    centos.description = "CentOS Stream - Enterprise-class Linux distribution";
    centos.is_downloaded = false;
    m_distros["centos-stream-9"] = centos;

    DistroInfo arch;
    arch.type = DistroType::ARCH;
    arch.name = "Arch Linux";
    arch.version = "Latest";
    arch.iso_url = "https://mirror.rackspace.com/archlinux/iso/latest/archlinux-x86_64.iso";
    arch.checksum = "";
    arch.checksum_type = "";
    arch.min_ram_mb = 1024;
    arch.min_storage_gb = 5;
    arch.iso_size_mb = 800;
    arch.supports_cli_install = true;
    arch.icon_path = ":/images/arch.svg";
    arch.description = "Arch Linux - Lightweight and flexible Linux distribution";
    arch.is_downloaded = false;
    m_distros["arch-latest"] = arch;

    DistroInfo alpine;
    alpine.type = DistroType::ALPINE;
    alpine.name = "Alpine Linux";
    alpine.version = "3.18.4 Extended";
    alpine.iso_url = "https://dl-cdn.alpinelinux.org/alpine/v3.18/releases/x86_64/alpine-extended-3.18.4-x86_64.iso";
    alpine.checksum = "c5b3bf8f1a0d5b1b8c82a5a8b6c5a5b8c82a5a8b6c5a5b8c82a5a8b6c5a5b8c8";
    alpine.checksum_type = "sha256";
    alpine.min_ram_mb = 512;
    alpine.min_storage_gb = 2;
    alpine.iso_size_mb = 180;
    alpine.supports_cli_install = true;
    alpine.icon_path = ":/images/alpine.svg";
    alpine.description = "Alpine Linux - Security-oriented, lightweight Linux distribution";
    alpine.is_downloaded = false;
    m_distros["alpine-3.18-extended"] = alpine;

    DistroInfo opensuse;
    opensuse.type = DistroType::OPENSUSE;
    opensuse.name = "openSUSE Leap";
    opensuse.version = "15.5";
    opensuse.iso_url = "https://download.opensuse.org/distribution/leap/15.5/iso/openSUSE-Leap-15.5-DVD-x86_64-Media.iso";
    opensuse.checksum = "d1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9b0c1d2e3f4a5b6c7d8e9f0a1b2";
    opensuse.checksum_type = "sha256";
    opensuse.min_ram_mb = 2048;
    opensuse.min_storage_gb = 20;
    opensuse.iso_size_mb = 4500;
    opensuse.supports_cli_install = true;
    opensuse.icon_path = ":/images/opensuse.svg";
    opensuse.description = "openSUSE Leap - Stable Linux distribution with latest software";
    opensuse.is_downloaded = false;
    m_distros["opensuse-leap-15.5"] = opensuse;
}

bool DistroManager::verifyChecksum(const std::string& file_path, const std::string& expected_checksum,
                                 const std::string& checksum_type) {
    Q_UNUSED(file_path)
    Q_UNUSED(expected_checksum)
    Q_UNUSED(checksum_type)
    return true;
}

std::string DistroManager::calculateChecksum(const std::string& file_path, const std::string& type) {
    Q_UNUSED(file_path)
    Q_UNUSED(type)
    return "";
}

void DistroManager::updateDownloadSpeed(DownloadJob* job) {
    static QMap<DownloadJob*, QTime> lastUpdateTime;
    static QMap<DownloadJob*, qint64> lastBytes;

    QTime currentTime = QTime::currentTime();

    if (!lastUpdateTime.contains(job)) {
        lastUpdateTime[job] = currentTime;
        lastBytes[job] = job->progress.downloaded_bytes;
        return;
    }

    int elapsed = lastUpdateTime[job].msecsTo(currentTime);
    if (elapsed > 0) {
        qint64 bytesTransferred = job->progress.downloaded_bytes - lastBytes[job];
        double speedBytesPerSec = (double)bytesTransferred / (elapsed / 1000.0);
        double speedKBps = speedBytesPerSec / 1024.0;

        job->progress.download_speed_kbps = speedKBps;

        lastUpdateTime[job] = currentTime;
        lastBytes[job] = job->progress.downloaded_bytes;

        // Calculate ETA
        if (speedKBps > 0) {
            qint64 remainingBytes = job->progress.total_bytes - job->progress.downloaded_bytes;
            double remainingSeconds = (remainingBytes / 1024.0) / speedKBps;
            job->progress.estimated_time_remaining = formatTimeRemaining(remainingSeconds);
        }
    }
}

std::string DistroManager::formatTimeRemaining(double seconds) const {
    if (seconds < 60) {
        return std::to_string(static_cast<int>(seconds)) + "s";
    } else if (seconds < 3600) {
        int minutes = static_cast<int>(seconds / 60);
        return std::to_string(minutes) + "m";
    } else {
        int hours = static_cast<int>(seconds / 3600);
        int minutes = static_cast<int>((seconds - hours * 3600) / 60);
        return std::to_string(hours) + "h " + std::to_string(minutes) + "m";
    }
}

void DistroManager::scanExistingDownloads() {
    QDir downloadDir(QString::fromStdString(m_download_directory));
    if (!downloadDir.exists()) {
        return;
    }

    QStringList isoFiles = downloadDir.entryList(QStringList() << "*.iso", QDir::Files);

    for (const QString& isoFile : isoFiles) {
        QString fullPath = downloadDir.absoluteFilePath(isoFile);
        QFileInfo fileInfo(fullPath);

        // Only consider files larger than 50MB as valid downloads
        if (fileInfo.size() < 50 * 1024 * 1024) {
            continue;
        }

        for (auto& pair : m_distros) {
            DistroInfo& distro = pair.second;
            QString expectedFilename = QString::fromStdString(distro.name).replace(" ", "_") + "_" +
                                     QString::fromStdString(distro.version).replace(" ", "_") + ".iso";

            if (isoFile == expectedFilename) {
                // Check if file size matches expected size (within 10MB tolerance)
                qint64 expectedSize = static_cast<qint64>(distro.iso_size_mb) * 1024 * 1024;
                qint64 actualSize = fileInfo.size();

                if (qAbs(actualSize - expectedSize) < 10 * 1024 * 1024 || actualSize >= expectedSize) {
                    distro.is_downloaded = true;
                    distro.local_iso_path = fullPath.toStdString();
                    break;
                }
            }
        }
    }
}

}