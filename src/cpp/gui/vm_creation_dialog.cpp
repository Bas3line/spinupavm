#include "gui/vm_creation_dialog.h"
#include "core/vm_manager.h"
#include "core/distro_manager.h"
#include "core/resource_manager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QDialogButtonBox>

namespace SpinUpVM {

VMCreationDialog::VMCreationDialog(VMManager* vm_manager, DistroManager* distro_manager,
                                 ResourceManager* resource_manager, QWidget* parent)
    : QDialog(parent)
    , m_vm_manager(vm_manager)
    , m_distro_manager(distro_manager)
    , m_resource_manager(resource_manager)
{
    setWindowTitle("Create New Virtual Machine");
    setModal(true);
    setFixedSize(700, 800);

    setStyleSheet(R"(
        QDialog {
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
        }
        QLineEdit, QComboBox, QSpinBox {
            background-color: #404040;
            border: 2px solid #555;
            border-radius: 6px;
            padding: 8px;
            color: #ffffff;
            font-size: 14px;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus {
            border-color: #0078d4;
        }
        QCheckBox {
            color: #ffffff;
            font-size: 14px;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border: 2px solid #555;
            border-radius: 4px;
            background-color: #404040;
        }
        QCheckBox::indicator:checked {
            background-color: #0078d4;
            border-color: #106ebe;
        }
        QPushButton {
            background-color: #0078d4;
            border: none;
            border-radius: 8px;
            padding: 12px 24px;
            color: #ffffff;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #106ebe;
        }
        QPushButton:pressed {
            background-color: #005a9e;
        }
        QPushButton:disabled {
            background-color: #555;
            color: #999;
        }
    )");

    setupUI();
    populateDistros();
    updateResourceInfo();

    connect(m_distro_combo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &VMCreationDialog::onDistroChanged);
    connect(m_ram_spin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &VMCreationDialog::onResourceChanged);
    connect(m_storage_spin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &VMCreationDialog::onResourceChanged);
    connect(m_cpu_spin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &VMCreationDialog::onResourceChanged);
    connect(m_download_button, &QPushButton::clicked,
            this, &VMCreationDialog::onDownloadDistro);
    connect(m_create_button, &QPushButton::clicked,
            this, &VMCreationDialog::createVM);
    connect(m_cancel_button, &QPushButton::clicked,
            this, &QDialog::reject);

    validateForm();
}

void VMCreationDialog::setupUI() {
    auto* main_layout = new QVBoxLayout(this);

    auto* basic_group = new QGroupBox("Basic Configuration");
    auto* basic_layout = new QFormLayout(basic_group);

    m_name_edit = new QLineEdit();
    m_name_edit->setPlaceholderText("Enter VM name");
    basic_layout->addRow("Name:", m_name_edit);

    m_distro_combo = new QComboBox();
    basic_layout->addRow("Distribution:", m_distro_combo);

    m_cli_mode_check = new QCheckBox("Command Line Only (no GUI)");
    basic_layout->addRow("Install Mode:", m_cli_mode_check);

    m_distro_info_label = new QLabel();
    m_distro_info_label->setWordWrap(true);
    basic_layout->addRow("Info:", m_distro_info_label);

    auto* download_layout = new QHBoxLayout();
    m_download_button = new QPushButton("Download ISO");
    m_download_progress = new QProgressBar();
    m_download_progress->setVisible(false);
    download_layout->addWidget(m_download_button);
    download_layout->addWidget(m_download_progress);
    basic_layout->addRow("ISO:", download_layout);

    main_layout->addWidget(basic_group);

    auto* resource_group = new QGroupBox("Resource Allocation");
    auto* resource_layout = new QFormLayout(resource_group);

    m_ram_spin = new QSpinBox();
    m_ram_spin->setRange(512, 32768);
    m_ram_spin->setValue(2048);
    m_ram_spin->setSuffix(" MB");
    resource_layout->addRow("RAM:", m_ram_spin);

    m_storage_spin = new QSpinBox();
    m_storage_spin->setRange(5, 1000);
    m_storage_spin->setValue(20);
    m_storage_spin->setSuffix(" GB");
    resource_layout->addRow("Storage:", m_storage_spin);

    m_cpu_spin = new QSpinBox();
    m_cpu_spin->setRange(1, 16);
    m_cpu_spin->setValue(2);
    m_cpu_spin->setSuffix(" cores");
    resource_layout->addRow("CPU Cores:", m_cpu_spin);

    m_resource_warning_label = new QLabel();
    m_resource_warning_label->setWordWrap(true);
    m_resource_warning_label->setStyleSheet("color: red;");
    resource_layout->addRow("Warning:", m_resource_warning_label);

    main_layout->addWidget(resource_group);

    auto* button_layout = new QHBoxLayout();
    m_create_button = new QPushButton("Create VM");
    m_cancel_button = new QPushButton("Cancel");
    button_layout->addStretch();
    button_layout->addWidget(m_create_button);
    button_layout->addWidget(m_cancel_button);

    main_layout->addLayout(button_layout);
}

void VMCreationDialog::populateDistros() {
    m_available_distros = m_distro_manager->getAvailableDistros();

    m_distro_combo->clear();
    for (const auto& distro : m_available_distros) {
        QString label = QString("%1 %2").arg(QString::fromStdString(distro.name))
                                        .arg(QString::fromStdString(distro.version));
        if (distro.is_downloaded) {
            label += " (Downloaded)";
        }
        m_distro_combo->addItem(label);
    }
}

void VMCreationDialog::onDistroChanged() {
    int index = m_distro_combo->currentIndex();
    if (index >= 0 && index < static_cast<int>(m_available_distros.size())) {
        const auto& distro = m_available_distros[index];

        m_distro_info_label->setText(QString::fromStdString(distro.description));

        m_ram_spin->setMinimum(static_cast<int>(distro.min_ram_mb));
        m_storage_spin->setMinimum(static_cast<int>(distro.min_storage_gb));

        if (m_ram_spin->value() < static_cast<int>(distro.min_ram_mb)) {
            m_ram_spin->setValue(static_cast<int>(distro.min_ram_mb));
        }
        if (m_storage_spin->value() < static_cast<int>(distro.min_storage_gb)) {
            m_storage_spin->setValue(static_cast<int>(distro.min_storage_gb));
        }

        m_cli_mode_check->setEnabled(distro.supports_cli_install);
        if (!distro.supports_cli_install) {
            m_cli_mode_check->setChecked(false);
        }

        updateDownloadButton();
    }
    validateForm();
}

void VMCreationDialog::onResourceChanged() {
    updateResourceInfo();
    validateForm();
}

void VMCreationDialog::onDownloadDistro() {
    int index = m_distro_combo->currentIndex();
    if (index >= 0 && index < static_cast<int>(m_available_distros.size())) {
        const auto& distro = m_available_distros[index];
        // TODO: Start download
        QMessageBox::information(this, "Download",
                                QString("Starting download of %1...")
                                .arg(QString::fromStdString(distro.name)));
    }
}

void VMCreationDialog::updateResourceInfo() {
    VMConfig config;
    config.ram_mb = m_ram_spin->value();
    config.storage_gb = m_storage_spin->value();
    config.cpu_cores = m_cpu_spin->value();

    if (!m_resource_manager->canAllocateResources(config)) {
        m_resource_warning_label->setText("Insufficient system resources!");
        m_resource_warning_label->setVisible(true);
    } else {
        m_resource_warning_label->setVisible(false);
    }
}

void VMCreationDialog::updateDownloadButton() {
    int index = m_distro_combo->currentIndex();
    if (index >= 0 && index < static_cast<int>(m_available_distros.size())) {
        const auto& distro = m_available_distros[index];
        m_download_button->setEnabled(!distro.is_downloaded);
        m_download_button->setText(distro.is_downloaded ? "Downloaded" : "Download ISO");
    }
}

void VMCreationDialog::validateForm() {
    bool valid = true;

    if (m_name_edit->text().trimmed().isEmpty()) {
        valid = false;
    }

    if (m_distro_combo->currentIndex() < 0) {
        valid = false;
    }

    int index = m_distro_combo->currentIndex();
    if (index >= 0 && index < static_cast<int>(m_available_distros.size())) {
        const auto& distro = m_available_distros[index];
        if (!distro.is_downloaded) {
            valid = false;
        }
    }

    VMConfig config;
    config.ram_mb = m_ram_spin->value();
    config.storage_gb = m_storage_spin->value();
    config.cpu_cores = m_cpu_spin->value();

    if (!m_resource_manager->canAllocateResources(config)) {
        valid = false;
    }

    m_create_button->setEnabled(valid);
}

void VMCreationDialog::createVM() {
    int distro_index = m_distro_combo->currentIndex();
    if (distro_index < 0 || distro_index >= static_cast<int>(m_available_distros.size())) {
        return;
    }

    const auto& selected_distro = m_available_distros[distro_index];

    VMConfig config;
    config.name = m_name_edit->text().trimmed().toStdString();
    config.distro = selected_distro.type;
    config.mode = m_cli_mode_check->isChecked() ? InstallMode::CLI_ONLY : InstallMode::GUI;
    config.ram_mb = m_ram_spin->value();
    config.storage_gb = m_storage_spin->value();
    config.cpu_cores = m_cpu_spin->value();
    config.iso_path = selected_distro.local_iso_path;

    std::string vm_id = m_vm_manager->createVM(config);
    if (!vm_id.empty()) {
        QMessageBox::information(this, "Success", "Virtual machine created successfully!");
        accept();
    } else {
        QMessageBox::critical(this, "Error", "Failed to create virtual machine!");
    }
}

}