#include "vm/vm_instance.h"
#include <QDir>
#include <QStandardPaths>
#include <QDebug>
#include <sstream>

namespace SpinUpVM {

VMInstance::VMInstance(const VMConfig& config, QObject* parent)
    : QObject(parent)
    , m_config(config)
    , m_state(VMState::STOPPED)
    , m_process(std::make_unique<QProcess>(this))
    , m_qemu_path("qemu-system-x86_64")
{
    connect(m_process.get(), QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &VMInstance::onProcessFinished);
    connect(m_process.get(), &QProcess::errorOccurred,
            this, &VMInstance::onProcessError);
}

VMInstance::~VMInstance() {
    if (m_state == VMState::RUNNING) {
        stop();
    }
}

bool VMInstance::create() {
    if (m_state != VMState::STOPPED) {
        return false;
    }

    setState(VMState::CREATING);

    if (!createDiskImage()) {
        setState(VMState::ERROR);
        return false;
    }

    if (!setupNetworking()) {
        setState(VMState::ERROR);
        return false;
    }

    setState(VMState::STOPPED);
    return true;
}

bool VMInstance::start() {
    if (m_state != VMState::STOPPED) {
        return false;
    }

    std::string command = generateQemuCommand();

    m_process->start(QString::fromStdString(command));
    if (!m_process->waitForStarted(5000)) {
        emit errorOccurred("Failed to start VM process");
        setState(VMState::ERROR);
        return false;
    }

    setState(VMState::RUNNING);
    return true;
}

bool VMInstance::stop() {
    if (m_state != VMState::RUNNING && m_state != VMState::PAUSED) {
        return false;
    }

    m_process->terminate();
    if (!m_process->waitForFinished(10000)) {
        m_process->kill();
        m_process->waitForFinished(5000);
    }

    setState(VMState::STOPPED);
    return true;
}

bool VMInstance::pause() {
    if (m_state != VMState::RUNNING) {
        return false;
    }

    setState(VMState::PAUSED);
    return true;
}

bool VMInstance::resume() {
    if (m_state != VMState::PAUSED) {
        return false;
    }

    setState(VMState::RUNNING);
    return true;
}

bool VMInstance::destroy() {
    if (m_state == VMState::RUNNING || m_state == VMState::PAUSED) {
        stop();
    }

    setState(VMState::DELETING);

    QFile diskFile(QString::fromStdString(m_config.disk_path));
    if (diskFile.exists() && !diskFile.remove()) {
        emit errorOccurred("Failed to delete disk image");
        setState(VMState::ERROR);
        return false;
    }

    setState(VMState::STOPPED);
    return true;
}

void VMInstance::updateConfig(const VMConfig& config) {
    if (m_state != VMState::STOPPED) {
        return;
    }
    m_config = config;
}

bool VMInstance::createDiskImage() {
    QDir dir;
    QString diskDir = QFileInfo(QString::fromStdString(m_config.disk_path)).absolutePath();
    if (!dir.mkpath(diskDir)) {
        emit errorOccurred("Failed to create disk directory");
        return false;
    }

    std::stringstream cmd;
    cmd << "qemu-img create -f qcow2 \"" << m_config.disk_path << "\" " << m_config.storage_gb << "G";

    return executeCommand(cmd.str());
}

bool VMInstance::setupNetworking() {
    return true;
}

std::string VMInstance::generateQemuCommand() const {
    std::stringstream cmd;

    cmd << m_qemu_path.toStdString();
    cmd << " -name \"" << m_config.name << "\"";
    cmd << " -m " << m_config.ram_mb;
    cmd << " -smp " << m_config.cpu_cores;
    cmd << " -drive file=\"" << m_config.disk_path << "\",format=qcow2";

    if (!m_config.iso_path.empty()) {
        cmd << " -cdrom \"" << m_config.iso_path << "\"";
        cmd << " -boot d";
    }

    cmd << " -netdev user,id=net0";
    cmd << " -device virtio-net-pci,netdev=net0";
    cmd << " -enable-kvm";
    cmd << " -cpu host";
    cmd << " -display gtk";

    return cmd.str();
}

void VMInstance::setState(VMState newState) {
    if (m_state != newState) {
        VMState oldState = m_state;
        m_state = newState;
        emit stateChanged(newState, oldState);
    }
}

bool VMInstance::executeCommand(const std::string& command) {
    QProcess process;
    process.start(QString::fromStdString(command));

    if (!process.waitForFinished(30000)) {
        emit errorOccurred("Command execution timeout");
        return false;
    }

    if (process.exitCode() != 0) {
        QString error = process.readAllStandardError();
        emit errorOccurred("Command failed: " + error);
        return false;
    }

    return true;
}

void VMInstance::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus) {
    Q_UNUSED(exitCode)
    Q_UNUSED(exitStatus)

    if (m_state == VMState::RUNNING || m_state == VMState::PAUSED) {
        setState(VMState::STOPPED);
    }
}

void VMInstance::onProcessError(QProcess::ProcessError error) {
    Q_UNUSED(error)

    QString errorMsg = m_process->errorString();
    emit errorOccurred("VM process error: " + errorMsg);
    setState(VMState::ERROR);
}

}