#include "vm/vm_controller.h"
#include "utils/system_utils.h"
#include <QProcess>

namespace SpinUpVM {

VMController::VMController(QObject* parent)
    : QObject(parent)
    , m_virtualization_ready(false)
{
}

VMController::~VMController() {
}

bool VMController::initializeVirtualization() {
    bool success = checkQemuInstallation() && checkKvmSupport() && checkVirtualizationExtensions();
    m_virtualization_ready = success;
    emit virtualizationInitialized(success);
    return success;
}

bool VMController::checkSystemRequirements() {
    bool passed = SystemUtils::isQemuInstalled() &&
                 SystemUtils::isKvmAvailable() &&
                 SystemUtils::checkVirtualizationSupport();
    emit systemRequirementsChecked(passed);
    return passed;
}

std::vector<std::string> VMController::getAvailableVMTemplates() const {
    return {
        "ubuntu-desktop",
        "ubuntu-server",
        "fedora-workstation",
        "debian-netinst",
        "centos-stream",
        "arch-minimal",
        "alpine-extended"
    };
}

VMConfig VMController::getDefaultVMConfig(DistroType distro) const {
    VMConfig config;
    config.distro = distro;
    config.mode = InstallMode::GUI;
    config.cpu_cores = 2;

    switch (distro) {
        case DistroType::UBUNTU:
            config.name = "Ubuntu VM";
            config.ram_mb = 4096;
            config.storage_gb = 25;
            break;
        case DistroType::FEDORA:
            config.name = "Fedora VM";
            config.ram_mb = 2048;
            config.storage_gb = 20;
            break;
        case DistroType::DEBIAN:
            config.name = "Debian VM";
            config.ram_mb = 1024;
            config.storage_gb = 10;
            break;
        case DistroType::CENTOS:
            config.name = "CentOS VM";
            config.ram_mb = 2048;
            config.storage_gb = 20;
            break;
        case DistroType::ARCH:
            config.name = "Arch Linux VM";
            config.ram_mb = 1024;
            config.storage_gb = 8;
            break;
        case DistroType::ALPINE:
            config.name = "Alpine Linux VM";
            config.ram_mb = 512;
            config.storage_gb = 4;
            break;
        case DistroType::OPENSUSE:
            config.name = "openSUSE VM";
            config.ram_mb = 2048;
            config.storage_gb = 20;
            break;
    }

    return config;
}

bool VMController::checkQemuInstallation() {
    return SystemUtils::isQemuInstalled();
}

bool VMController::checkKvmSupport() {
    return SystemUtils::isKvmAvailable();
}

bool VMController::checkVirtualizationExtensions() {
    return SystemUtils::checkVirtualizationSupport();
}

}