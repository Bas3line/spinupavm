#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <cstdint>

namespace SpinUpVM {

enum class VMState {
    STOPPED,
    RUNNING,
    PAUSED,
    CREATING,
    DELETING,
    ERROR
};

enum class DistroType {
    UBUNTU,
    FEDORA,
    DEBIAN,
    CENTOS,
    ARCH,
    ALPINE,
    OPENSUSE
};

enum class InstallMode {
    GUI,
    CLI_ONLY
};

struct VMConfig {
    std::string id;
    std::string name;
    DistroType distro;
    InstallMode mode;
    uint64_t ram_mb;
    uint64_t storage_gb;
    uint32_t cpu_cores;
    std::string iso_path;
    std::string disk_path;
    std::vector<std::string> network_interfaces;
};

struct SystemResources {
    uint64_t total_ram_mb;
    uint64_t available_ram_mb;
    uint64_t total_storage_gb;
    uint64_t available_storage_gb;
    uint32_t total_cpu_cores;
    uint32_t available_cpu_cores;
};

struct DistroInfo {
    DistroType type;
    std::string name;
    std::string version;
    std::string iso_url;
    std::string checksum;
    std::string checksum_type;
    uint64_t min_ram_mb;
    uint64_t min_storage_gb;
    uint64_t iso_size_mb;
    bool supports_cli_install;
    std::string icon_path;
    std::string description;
    bool is_downloaded;
    std::string local_iso_path;
};

enum class DownloadState {
    NOT_STARTED,
    DOWNLOADING,
    VERIFYING,
    COMPLETED,
    FAILED,
    CANCELLED
};

struct DownloadProgress {
    std::string distro_id;
    DownloadState state;
    uint64_t downloaded_bytes;
    uint64_t total_bytes;
    double progress_percent;
    double download_speed_kbps;
    std::string error_message;
    std::string estimated_time_remaining;
};

}