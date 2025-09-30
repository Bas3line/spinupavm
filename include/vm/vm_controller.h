#pragma once

#include "common/types.h"
#include <QObject>
#include <memory>

namespace SpinUpVM {

class VMInstance;
class VMManager;

class VMController : public QObject {
    Q_OBJECT

public:
    explicit VMController(QObject* parent = nullptr);
    ~VMController();

    bool initializeVirtualization();
    bool checkSystemRequirements();

    std::vector<std::string> getAvailableVMTemplates() const;
    VMConfig getDefaultVMConfig(DistroType distro) const;

signals:
    void virtualizationInitialized(bool success);
    void systemRequirementsChecked(bool passed);

private:
    bool checkQemuInstallation();
    bool checkKvmSupport();
    bool checkVirtualizationExtensions();

    bool m_virtualization_ready;
};

}