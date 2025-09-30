#include "core/resource_manager.h"
#include <QStorageInfo>
#include <QThread>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QRegularExpression>
#include <algorithm>

namespace SpinUpVM {

ResourceManager::ResourceManager(QObject* parent)
    : QObject(parent)
    , m_monitor_timer(new QTimer(this))
    , m_monitoring_active(false)
{
    connect(m_monitor_timer, &QTimer::timeout, this, &ResourceManager::updateResources);
    m_monitor_timer->setInterval(1000); // Update every second for real-time monitoring

    m_cached_resources = calculateSystemResources();
}

ResourceManager::~ResourceManager() {
    stopMonitoring();
}

SystemResources ResourceManager::getSystemResources() const {
    return m_cached_resources;
}

SystemResources ResourceManager::getAvailableResources() const {
    SystemResources available = m_cached_resources;

    uint64_t used_ram = getUsedRAM();
    uint64_t used_storage = getUsedStorage();
    uint32_t used_cpu = getUsedCPUCores();

    available.available_ram_mb = (available.total_ram_mb > used_ram)
        ? available.total_ram_mb - used_ram : 0;
    available.available_storage_gb = (available.total_storage_gb > used_storage)
        ? available.total_storage_gb - used_storage : 0;
    available.available_cpu_cores = (available.total_cpu_cores > used_cpu)
        ? available.total_cpu_cores - used_cpu : 0;

    return available;
}

bool ResourceManager::canAllocateResources(const VMConfig& config) const {
    SystemResources available = getAvailableResources();

    return (config.ram_mb <= available.available_ram_mb &&
            config.storage_gb <= available.available_storage_gb &&
            config.cpu_cores <= available.available_cpu_cores);
}

bool ResourceManager::allocateResources(const std::string& vm_id, const VMConfig& config) {
    if (!canAllocateResources(config)) {
        return false;
    }

    auto it = std::find_if(m_allocations.begin(), m_allocations.end(),
                          [&vm_id](const ResourceAllocation& alloc) {
                              return alloc.vm_id == vm_id;
                          });

    if (it != m_allocations.end()) {
        return false;
    }

    ResourceAllocation allocation;
    allocation.vm_id = vm_id;
    allocation.ram_mb = config.ram_mb;
    allocation.storage_gb = config.storage_gb;
    allocation.cpu_cores = config.cpu_cores;

    m_allocations.push_back(allocation);
    return true;
}

bool ResourceManager::deallocateResources(const std::string& vm_id) {
    auto it = std::find_if(m_allocations.begin(), m_allocations.end(),
                          [&vm_id](const ResourceAllocation& alloc) {
                              return alloc.vm_id == vm_id;
                          });

    if (it == m_allocations.end()) {
        return false;
    }

    m_allocations.erase(it);
    return true;
}

uint64_t ResourceManager::getUsedRAM() const {
    uint64_t used = 0;
    for (const auto& allocation : m_allocations) {
        used += allocation.ram_mb;
    }
    return used;
}

uint64_t ResourceManager::getUsedStorage() const {
    uint64_t used = 0;
    for (const auto& allocation : m_allocations) {
        used += allocation.storage_gb;
    }
    return used;
}

uint32_t ResourceManager::getUsedCPUCores() const {
    uint32_t used = 0;
    for (const auto& allocation : m_allocations) {
        used += allocation.cpu_cores;
    }
    return used;
}

std::vector<std::string> ResourceManager::getActiveVMs() const {
    std::vector<std::string> active_vms;
    for (const auto& allocation : m_allocations) {
        active_vms.push_back(allocation.vm_id);
    }
    return active_vms;
}

void ResourceManager::startMonitoring() {
    if (!m_monitoring_active) {
        m_monitoring_active = true;
        m_monitor_timer->start();
    }
}

void ResourceManager::stopMonitoring() {
    if (m_monitoring_active) {
        m_monitoring_active = false;
        m_monitor_timer->stop();
    }
}

void ResourceManager::updateResources() {
    SystemResources new_resources = calculateSystemResources();
    SystemResources available = getAvailableResources();

    m_cached_resources = new_resources;
    emit resourcesUpdated(m_cached_resources, available);

    if (available.available_ram_mb < 1024) {
        emit lowMemoryWarning(available.available_ram_mb);
    }

    if (available.available_storage_gb < 5) {
        emit lowStorageWarning(available.available_storage_gb);
    }
}

SystemResources ResourceManager::calculateSystemResources() const {
    SystemResources resources;

    uint64_t total_ram = getTotalRAM();
    uint64_t available_ram = getAvailableRAM();

    resources.total_ram_mb = total_ram;
    resources.available_ram_mb = available_ram;
    resources.total_storage_gb = getTotalStorage();
    resources.available_storage_gb = getAvailableStorage();
    resources.total_cpu_cores = getTotalCPUCores();
    resources.available_cpu_cores = resources.total_cpu_cores;

    return resources;
}

uint64_t ResourceManager::getTotalRAM() const {
    QFile meminfo("/proc/meminfo");
    if (!meminfo.open(QIODevice::ReadOnly)) {
        return 8192; // Default fallback
    }

    QTextStream stream(&meminfo);
    QString line;
    while (!stream.atEnd()) {
        line = stream.readLine();
        if (line.startsWith("MemTotal:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"));
            if (parts.size() >= 2) {
                bool ok;
                uint64_t kb = parts[1].toULongLong(&ok);
                if (ok) {
                    return kb / 1024; // Convert KB to MB
                }
            }
        }
    }

    return 8192; // Default fallback
}

uint64_t ResourceManager::getAvailableRAM() const {
    QFile meminfo("/proc/meminfo");
    if (!meminfo.open(QIODevice::ReadOnly)) {
        return 4096;
    }

    uint64_t mem_available = 0;
    QTextStream stream(&meminfo);
    QString line;
    while (!stream.atEnd()) {
        line = stream.readLine();
        if (line.startsWith("MemAvailable:")) {
            QStringList parts = line.split(QRegularExpression("\\s+"));
            if (parts.size() >= 2) {
                bool ok;
                uint64_t kb = parts[1].toULongLong(&ok);
                if (ok) {
                    mem_available = kb / 1024; // Convert KB to MB
                    break;
                }
            }
        }
    }

    return mem_available > 0 ? mem_available : 4096;
}

uint64_t ResourceManager::getTotalStorage() const {
    QStorageInfo storage = QStorageInfo::root();
    return storage.bytesTotal() / (1024 * 1024 * 1024);
}

uint64_t ResourceManager::getAvailableStorage() const {
    QStorageInfo storage = QStorageInfo::root();
    return storage.bytesAvailable() / (1024 * 1024 * 1024);
}

uint32_t ResourceManager::getTotalCPUCores() const {
    return QThread::idealThreadCount();
}

}