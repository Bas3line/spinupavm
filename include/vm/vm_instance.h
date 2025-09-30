#pragma once

#include "common/types.h"
#include <QObject>
#include <QProcess>
#include <memory>

namespace SpinUpVM {

class VMInstance : public QObject {
    Q_OBJECT

public:
    explicit VMInstance(const VMConfig& config, QObject* parent = nullptr);
    ~VMInstance();

    bool create();
    bool start();
    bool stop();
    bool pause();
    bool resume();
    bool destroy();

    VMState getState() const { return m_state; }
    const VMConfig& getConfig() const { return m_config; }
    std::string getId() const { return m_config.id; }
    std::string getName() const { return m_config.name; }

    bool isRunning() const { return m_state == VMState::RUNNING; }
    bool isStopped() const { return m_state == VMState::STOPPED; }
    bool isPaused() const { return m_state == VMState::PAUSED; }

    void updateConfig(const VMConfig& config);

signals:
    void stateChanged(VMState newState, VMState oldState);
    void errorOccurred(const QString& error);

private slots:
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessError(QProcess::ProcessError error);

private:
    bool createDiskImage();
    bool setupNetworking();
    std::string generateQemuCommand() const;
    void setState(VMState newState);
    bool executeCommand(const std::string& command);

    VMConfig m_config;
    VMState m_state;
    std::unique_ptr<QProcess> m_process;
    QString m_qemu_path;
};

}