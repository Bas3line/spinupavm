#pragma once

#include "common/types.h"
#include "vm/vm_instance.h"
#include <QObject>
#include <unordered_map>
#include <memory>

namespace SpinUpVM {

class VMManager : public QObject {
    Q_OBJECT

public:
    explicit VMManager(QObject* parent = nullptr);
    ~VMManager();

    std::string createVM(const VMConfig& config);
    bool deleteVM(const std::string& vm_id);
    bool startVM(const std::string& vm_id);
    bool stopVM(const std::string& vm_id);
    bool pauseVM(const std::string& vm_id);
    bool resumeVM(const std::string& vm_id);

    VMInstance* getVM(const std::string& vm_id) const;
    std::vector<VMInstance*> getAllVMs() const;
    std::vector<VMInstance*> getRunningVMs() const;

    bool updateVMConfig(const std::string& vm_id, const VMConfig& config);

    void saveConfiguration() const;
    void loadConfiguration();

signals:
    void vmCreated(const QString& vmId);
    void vmDeleted(const QString& vmId);
    void vmStateChanged(const QString& vmId, VMState newState, VMState oldState);
    void vmError(const QString& vmId, const QString& error);

private slots:
    void onVMStateChanged(VMState newState, VMState oldState);
    void onVMError(const QString& error);

private:
    std::string generateVMId() const;
    void connectVMSignals(VMInstance* vm);
    void disconnectVMSignals(VMInstance* vm);

    std::unordered_map<std::string, std::unique_ptr<VMInstance>> m_vms;
    std::string m_config_file;
};

}