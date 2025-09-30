#pragma once

#include "common/types.h"
#include <QObject>
#include <QTimer>

namespace SpinUpVM {

class ResourceManager : public QObject {
    Q_OBJECT

public:
    explicit ResourceManager(QObject* parent = nullptr);
    ~ResourceManager();

    SystemResources getSystemResources() const;
    SystemResources getAvailableResources() const;

    bool canAllocateResources(const VMConfig& config) const;
    bool allocateResources(const std::string& vm_id, const VMConfig& config);
    bool deallocateResources(const std::string& vm_id);

    uint64_t getUsedRAM() const;
    uint64_t getUsedStorage() const;
    uint32_t getUsedCPUCores() const;

    std::vector<std::string> getActiveVMs() const;

    void startMonitoring();
    void stopMonitoring();

signals:
    void resourcesUpdated(const SystemResources& total, const SystemResources& available);
    void lowMemoryWarning(uint64_t available_mb);
    void lowStorageWarning(uint64_t available_gb);

private slots:
    void updateResources();

private:
    SystemResources calculateSystemResources() const;
    uint64_t getTotalRAM() const;
    uint64_t getAvailableRAM() const;
    uint64_t getTotalStorage() const;
    uint64_t getAvailableStorage() const;
    uint32_t getTotalCPUCores() const;

    struct ResourceAllocation {
        std::string vm_id;
        uint64_t ram_mb;
        uint64_t storage_gb;
        uint32_t cpu_cores;
    };

    std::vector<ResourceAllocation> m_allocations;
    QTimer* m_monitor_timer;
    SystemResources m_cached_resources;
    bool m_monitoring_active;
};

}