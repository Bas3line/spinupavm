#include "gui/resource_monitor.h"
#include "core/resource_manager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QProgressBar>
#include <QLabel>
#include <QDebug>

namespace SpinUpVM {

ResourceMonitor::ResourceMonitor(ResourceManager* resource_manager, QWidget* parent)
    : QWidget(parent)
    , m_resource_manager(resource_manager)
    , m_update_timer(new QTimer(this))
{
    setupUI();

    setStyleSheet(R"(
        QWidget {
            background-color: #2b2b2b;
            color: #ffffff;
        }
        QGroupBox {
            font-size: 16px;
            font-weight: bold;
            border: 2px solid #555;
            border-radius: 12px;
            margin-top: 12px;
            padding-top: 8px;
            background-color: #3a3a3a;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 4px 12px;
            background-color: #0078d4;
            border-radius: 6px;
            color: #ffffff;
        }
        QLabel {
            color: #ffffff;
            font-size: 13px;
            font-weight: 600;
            margin: 4px 0px;
        }
        QProgressBar {
            border: 2px solid #555;
            border-radius: 8px;
            text-align: center;
            background-color: #2b2b2b;
            height: 20px;
        }
        QProgressBar::chunk {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                      stop:0 #00d4aa, stop:0.5 #0078d4, stop:1 #7b68ee);
            border-radius: 6px;
        }
    )");

    connect(m_resource_manager, &ResourceManager::resourcesUpdated,
            this, &ResourceMonitor::onResourcesUpdated);
    connect(m_update_timer, &QTimer::timeout,
            this, &ResourceMonitor::updateDisplay);

    m_update_timer->start(1000);
    updateDisplay();
}

void ResourceMonitor::setupUI() {
    auto* main_layout = new QVBoxLayout(this);

    auto* system_group = new QGroupBox("System Resources (Live)");
    auto* system_layout = new QVBoxLayout(system_group);

    createResourceBar("RAM", m_ram_bar, m_ram_text);
    system_layout->addWidget(new QLabel("Memory Usage:"));
    system_layout->addWidget(m_ram_bar);
    system_layout->addWidget(m_ram_text);

    createResourceBar("Storage", m_storage_bar, m_storage_text);
    system_layout->addWidget(new QLabel("Storage Usage:"));
    system_layout->addWidget(m_storage_bar);
    system_layout->addWidget(m_storage_text);

    createResourceBar("CPU", m_cpu_bar, m_cpu_text);
    system_layout->addWidget(new QLabel("CPU Cores:"));
    system_layout->addWidget(m_cpu_bar);
    system_layout->addWidget(m_cpu_text);

    main_layout->addWidget(system_group);

    // VM Resources Group
    auto* vm_resource_group = new QGroupBox("VM Resource Usage");
    auto* vm_resource_layout = new QVBoxLayout(vm_resource_group);

    createResourceBar("VM RAM", m_vm_ram_bar, m_vm_ram_text);
    vm_resource_layout->addWidget(new QLabel("VM Memory Allocation:"));
    vm_resource_layout->addWidget(m_vm_ram_bar);
    vm_resource_layout->addWidget(m_vm_ram_text);

    createResourceBar("VM Storage", m_vm_storage_bar, m_vm_storage_text);
    vm_resource_layout->addWidget(new QLabel("VM Storage Allocation:"));
    vm_resource_layout->addWidget(m_vm_storage_bar);
    vm_resource_layout->addWidget(m_vm_storage_text);

    createResourceBar("VM CPU", m_vm_cpu_bar, m_vm_cpu_text);
    vm_resource_layout->addWidget(new QLabel("VM CPU Allocation:"));
    vm_resource_layout->addWidget(m_vm_cpu_bar);
    vm_resource_layout->addWidget(m_vm_cpu_text);

    main_layout->addWidget(vm_resource_group);

    // VM Statistics Group
    auto* vm_stats_group = new QGroupBox("VM Statistics");
    auto* vm_stats_layout = new QVBoxLayout(vm_stats_group);

    m_total_vms_label = new QLabel("Total VMs: 0");
    m_running_vms_label = new QLabel("Running VMs: 0");

    vm_stats_layout->addWidget(m_total_vms_label);
    vm_stats_layout->addWidget(m_running_vms_label);

    main_layout->addWidget(vm_stats_group);
    main_layout->addStretch();
}

void ResourceMonitor::createResourceBar(const QString& label, QProgressBar*& bar, QLabel*& text) {
    Q_UNUSED(label)

    bar = new QProgressBar();
    bar->setRange(0, 100);
    bar->setTextVisible(false);

    text = new QLabel();
    text->setAlignment(Qt::AlignCenter);
}

void ResourceMonitor::updateDisplay() {
    SystemResources system = m_resource_manager->getSystemResources();
    SystemResources available = m_resource_manager->getAvailableResources();

    // Calculate actual system usage (not VM allocation)
    uint64_t system_used_ram = system.total_ram_mb - available.available_ram_mb;
    uint64_t system_used_storage = system.total_storage_gb - available.available_storage_gb;

    // Get VM allocations separately
    uint64_t vm_allocated_ram = m_resource_manager->getUsedRAM();
    uint64_t vm_allocated_storage = m_resource_manager->getUsedStorage();
    uint32_t vm_allocated_cpu = m_resource_manager->getUsedCPUCores();

    // System RAM usage
    if (system.total_ram_mb > 0) {
        int system_ram_percent = static_cast<int>((system_used_ram * 100) / system.total_ram_mb);
        m_ram_bar->setValue(system_ram_percent);
        m_ram_text->setText(QString("%1 GB / %2 GB (%3%)")
                           .arg(system_used_ram / 1024.0, 0, 'f', 1)
                           .arg(system.total_ram_mb / 1024.0, 0, 'f', 1)
                           .arg(system_ram_percent));
    }

    // System Storage usage
    if (system.total_storage_gb > 0) {
        int system_storage_percent = static_cast<int>((system_used_storage * 100) / system.total_storage_gb);
        m_storage_bar->setValue(system_storage_percent);
        m_storage_text->setText(QString("%1 GB / %2 GB (%3%)")
                               .arg(system_used_storage)
                               .arg(system.total_storage_gb)
                               .arg(system_storage_percent));
    }

    if (system.total_cpu_cores > 0) {
        int cpu_usage = 0; 
        m_cpu_bar->setValue(cpu_usage);
        m_cpu_text->setText(QString("%1 cores available")
                           .arg(system.total_cpu_cores));
    }

    if (system.total_ram_mb > 0 && vm_allocated_ram > 0) {
        int vm_ram_percent = static_cast<int>((vm_allocated_ram * 100) / system.total_ram_mb);
        m_vm_ram_bar->setValue(vm_ram_percent);
        m_vm_ram_text->setText(QString("%1 GB / %2 GB allocated (%3%)")
                              .arg(vm_allocated_ram / 1024.0, 0, 'f', 1)
                              .arg(system.total_ram_mb / 1024.0, 0, 'f', 1)
                              .arg(vm_ram_percent));
    } else {
        m_vm_ram_bar->setValue(0);
        m_vm_ram_text->setText("No VMs allocated");
    }

    if (system.total_storage_gb > 0 && vm_allocated_storage > 0) {
        int vm_storage_percent = static_cast<int>((vm_allocated_storage * 100) / system.total_storage_gb);
        m_vm_storage_bar->setValue(vm_storage_percent);
        m_vm_storage_text->setText(QString("%1 GB / %2 GB allocated (%3%)")
                                  .arg(vm_allocated_storage)
                                  .arg(system.total_storage_gb)
                                  .arg(vm_storage_percent));
    } else {
        m_vm_storage_bar->setValue(0);
        m_vm_storage_text->setText("No VMs allocated");
    }

    // VM CPU allocation
    if (system.total_cpu_cores > 0 && vm_allocated_cpu > 0) {
        int vm_cpu_percent = static_cast<int>((vm_allocated_cpu * 100) / system.total_cpu_cores);
        m_vm_cpu_bar->setValue(vm_cpu_percent);
        m_vm_cpu_text->setText(QString("%1 / %2 cores allocated (%3%)")
                              .arg(vm_allocated_cpu)
                              .arg(system.total_cpu_cores)
                              .arg(vm_cpu_percent));
    } else {
        m_vm_cpu_bar->setValue(0);
        m_vm_cpu_text->setText("No VMs allocated");
    }

    // VM Statistics
    auto active_vms = m_resource_manager->getActiveVMs();
    m_total_vms_label->setText(QString("Total VMs: %1").arg(active_vms.size()));
    m_running_vms_label->setText(QString("Running VMs: %1").arg(active_vms.size()));
}

void ResourceMonitor::onResourcesUpdated(const SystemResources& total, const SystemResources& available) {
    Q_UNUSED(total)
    Q_UNUSED(available)
    updateDisplay();
}

}