#pragma once

#include "common/types.h"
#include <QWidget>
#include <QTimer>
#include <QProgressBar>
#include <QLabel>

namespace SpinUpVM {

class ResourceManager;

class ResourceMonitor : public QWidget {
    Q_OBJECT

public:
    explicit ResourceMonitor(ResourceManager* resource_manager, QWidget* parent = nullptr);

private slots:
    void updateDisplay();
    void onResourcesUpdated(const SystemResources& total, const SystemResources& available);

private:
    void setupUI();
    void createResourceBar(const QString& label, QProgressBar*& bar, QLabel*& text);

    ResourceManager* m_resource_manager;

    QProgressBar* m_ram_bar;
    QProgressBar* m_storage_bar;
    QProgressBar* m_cpu_bar;

    QProgressBar* m_vm_ram_bar;
    QProgressBar* m_vm_storage_bar;
    QProgressBar* m_vm_cpu_bar;

    QLabel* m_ram_text;
    QLabel* m_storage_text;
    QLabel* m_cpu_text;

    QLabel* m_vm_ram_text;
    QLabel* m_vm_storage_text;
    QLabel* m_vm_cpu_text;

    QLabel* m_total_vms_label;
    QLabel* m_running_vms_label;

    QTimer* m_update_timer;
};

}