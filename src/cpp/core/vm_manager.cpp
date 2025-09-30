#include "core/vm_manager.h"
#include <QStandardPaths>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>
#include <QDebug>

namespace SpinUpVM {

VMManager::VMManager(QObject* parent)
    : QObject(parent)
{
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    m_config_file = QDir(configDir).absoluteFilePath("vms.json").toStdString();

    loadConfiguration();
}

VMManager::~VMManager() {
    saveConfiguration();
}

std::string VMManager::createVM(const VMConfig& config) {
    std::string vm_id = generateVMId();
    VMConfig vm_config = config;
    vm_config.id = vm_id;

    if (vm_config.disk_path.empty()) {
        QString vmDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(vmDir);
        vm_config.disk_path = QDir(vmDir).absoluteFilePath(
            QString::fromStdString(vm_config.name) + ".qcow2").toStdString();
    }

    auto vm = std::make_unique<VMInstance>(vm_config, this);
    connectVMSignals(vm.get());

    if (!vm->create()) {
        return "";
    }

    VMInstance* vm_ptr = vm.get();
    m_vms[vm_id] = std::move(vm);

    emit vmCreated(QString::fromStdString(vm_id));
    saveConfiguration();

    return vm_id;
}

bool VMManager::deleteVM(const std::string& vm_id) {
    auto it = m_vms.find(vm_id);
    if (it == m_vms.end()) {
        return false;
    }

    VMInstance* vm = it->second.get();
    disconnectVMSignals(vm);

    if (!vm->destroy()) {
        return false;
    }

    m_vms.erase(it);
    emit vmDeleted(QString::fromStdString(vm_id));
    saveConfiguration();

    return true;
}

bool VMManager::startVM(const std::string& vm_id) {
    auto it = m_vms.find(vm_id);
    if (it == m_vms.end()) {
        return false;
    }

    return it->second->start();
}

bool VMManager::stopVM(const std::string& vm_id) {
    auto it = m_vms.find(vm_id);
    if (it == m_vms.end()) {
        return false;
    }

    return it->second->stop();
}

bool VMManager::pauseVM(const std::string& vm_id) {
    auto it = m_vms.find(vm_id);
    if (it == m_vms.end()) {
        return false;
    }

    return it->second->pause();
}

bool VMManager::resumeVM(const std::string& vm_id) {
    auto it = m_vms.find(vm_id);
    if (it == m_vms.end()) {
        return false;
    }

    return it->second->resume();
}

VMInstance* VMManager::getVM(const std::string& vm_id) const {
    auto it = m_vms.find(vm_id);
    if (it != m_vms.end()) {
        return it->second.get();
    }
    return nullptr;
}

std::vector<VMInstance*> VMManager::getAllVMs() const {
    std::vector<VMInstance*> vms;
    for (const auto& pair : m_vms) {
        vms.push_back(pair.second.get());
    }
    return vms;
}

std::vector<VMInstance*> VMManager::getRunningVMs() const {
    std::vector<VMInstance*> running_vms;
    for (const auto& pair : m_vms) {
        if (pair.second->isRunning()) {
            running_vms.push_back(pair.second.get());
        }
    }
    return running_vms;
}

bool VMManager::updateVMConfig(const std::string& vm_id, const VMConfig& config) {
    auto it = m_vms.find(vm_id);
    if (it == m_vms.end()) {
        return false;
    }

    it->second->updateConfig(config);
    saveConfiguration();
    return true;
}

void VMManager::saveConfiguration() const {
    QJsonObject root;
    QJsonArray vms_array;

    for (const auto& pair : m_vms) {
        const VMConfig& config = pair.second->getConfig();
        QJsonObject vm_obj;

        vm_obj["id"] = QString::fromStdString(config.id);
        vm_obj["name"] = QString::fromStdString(config.name);
        vm_obj["distro"] = static_cast<int>(config.distro);
        vm_obj["mode"] = static_cast<int>(config.mode);
        vm_obj["ram_mb"] = static_cast<qint64>(config.ram_mb);
        vm_obj["storage_gb"] = static_cast<qint64>(config.storage_gb);
        vm_obj["cpu_cores"] = static_cast<int>(config.cpu_cores);
        vm_obj["iso_path"] = QString::fromStdString(config.iso_path);
        vm_obj["disk_path"] = QString::fromStdString(config.disk_path);

        QJsonArray interfaces_array;
        for (const auto& interface : config.network_interfaces) {
            interfaces_array.append(QString::fromStdString(interface));
        }
        vm_obj["network_interfaces"] = interfaces_array;

        vms_array.append(vm_obj);
    }

    root["vms"] = vms_array;

    QJsonDocument doc(root);
    QFile file(QString::fromStdString(m_config_file));
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
    }
}

void VMManager::loadConfiguration() {
    QFile file(QString::fromStdString(m_config_file));
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QJsonObject root = doc.object();
    QJsonArray vms_array = root["vms"].toArray();

    for (const auto& value : vms_array) {
        QJsonObject vm_obj = value.toObject();

        VMConfig config;
        config.id = vm_obj["id"].toString().toStdString();
        config.name = vm_obj["name"].toString().toStdString();
        config.distro = static_cast<DistroType>(vm_obj["distro"].toInt());
        config.mode = static_cast<InstallMode>(vm_obj["mode"].toInt());
        config.ram_mb = vm_obj["ram_mb"].toVariant().toULongLong();
        config.storage_gb = vm_obj["storage_gb"].toVariant().toULongLong();
        config.cpu_cores = vm_obj["cpu_cores"].toInt();
        config.iso_path = vm_obj["iso_path"].toString().toStdString();
        config.disk_path = vm_obj["disk_path"].toString().toStdString();

        QJsonArray interfaces_array = vm_obj["network_interfaces"].toArray();
        for (const auto& interface_value : interfaces_array) {
            config.network_interfaces.push_back(interface_value.toString().toStdString());
        }

        auto vm = std::make_unique<VMInstance>(config, this);
        connectVMSignals(vm.get());
        m_vms[config.id] = std::move(vm);
    }
}

std::string VMManager::generateVMId() const {
    return QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
}

void VMManager::connectVMSignals(VMInstance* vm) {
    connect(vm, &VMInstance::stateChanged,
            this, &VMManager::onVMStateChanged);
    connect(vm, &VMInstance::errorOccurred,
            this, &VMManager::onVMError);
}

void VMManager::disconnectVMSignals(VMInstance* vm) {
    disconnect(vm, nullptr, this, nullptr);
}

void VMManager::onVMStateChanged(VMState newState, VMState oldState) {
    VMInstance* vm = qobject_cast<VMInstance*>(sender());
    if (vm) {
        emit vmStateChanged(QString::fromStdString(vm->getId()), newState, oldState);
    }
}

void VMManager::onVMError(const QString& error) {
    VMInstance* vm = qobject_cast<VMInstance*>(sender());
    if (vm) {
        emit vmError(QString::fromStdString(vm->getId()), error);
    }
}

}