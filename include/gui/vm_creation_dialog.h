#pragma once

#include "common/types.h"
#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QProgressBar>

namespace SpinUpVM {

class VMManager;
class DistroManager;
class ResourceManager;

class VMCreationDialog : public QDialog {
    Q_OBJECT

public:
    explicit VMCreationDialog(VMManager* vm_manager, DistroManager* distro_manager,
                            ResourceManager* resource_manager, QWidget* parent = nullptr);

private slots:
    void onDistroChanged();
    void onResourceChanged();
    void onDownloadDistro();
    void validateForm();
    void createVM();

private:
    void setupUI();
    void populateDistros();
    void updateResourceInfo();
    void updateDownloadButton();

    VMManager* m_vm_manager;
    DistroManager* m_distro_manager;
    ResourceManager* m_resource_manager;

    QLineEdit* m_name_edit;
    QComboBox* m_distro_combo;
    QCheckBox* m_cli_mode_check;
    QSpinBox* m_ram_spin;
    QSpinBox* m_storage_spin;
    QSpinBox* m_cpu_spin;

    QLabel* m_distro_info_label;
    QLabel* m_resource_warning_label;
    QPushButton* m_download_button;
    QProgressBar* m_download_progress;

    QPushButton* m_create_button;
    QPushButton* m_cancel_button;

    std::vector<DistroInfo> m_available_distros;
};

}