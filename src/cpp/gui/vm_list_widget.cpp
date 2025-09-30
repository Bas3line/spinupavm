#include "gui/vm_list_widget.h"
#include "core/vm_manager.h"
#include <QListWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QStyle>

namespace SpinUpVM {

VMListWidget::VMListWidget(VMManager* vm_manager, QWidget* parent)
    : QWidget(parent)
    , m_vm_manager(vm_manager)
    , m_list_widget(new QListWidget(this))
    , m_layout(new QVBoxLayout(this))
{
    auto* header_label = new QLabel("Virtual Machines");
    header_label->setStyleSheet(R"(
        QLabel {
            font-size: 18px;
            font-weight: bold;
            color: #ffffff;
            padding: 12px;
            background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                                      stop:0 #0078d4, stop:1 #106ebe);
            border-radius: 8px;
            margin-bottom: 8px;
        }
    )");

    m_list_widget->setStyleSheet(R"(
        QListWidget {
            background-color: #404040;
            border: 1px solid #555;
            border-radius: 8px;
            padding: 8px;
            outline: none;
        }
        QListWidget::item {
            background-color: #4a4a4a;
            border: 1px solid #666;
            border-radius: 6px;
            padding: 12px;
            margin: 4px;
            color: #ffffff;
            font-size: 14px;
        }
        QListWidget::item:hover {
            background-color: #5a5a5a;
            border-color: #0078d4;
        }
        QListWidget::item:selected {
            background-color: #0078d4;
            border-color: #106ebe;
            color: #ffffff;
        }
    )");

    m_layout->addWidget(header_label);
    m_layout->addWidget(m_list_widget);
    m_layout->setSpacing(8);
    m_layout->setContentsMargins(12, 12, 12, 12);

    setStyleSheet(R"(
        QWidget {
            background-color: #2b2b2b;
            color: #ffffff;
        }
    )");

    connect(m_list_widget, &QListWidget::itemSelectionChanged,
            this, &VMListWidget::onItemSelectionChanged);
    connect(m_list_widget, &QListWidget::itemDoubleClicked,
            this, &VMListWidget::onItemDoubleClicked);

    populateVMList();
}

VMInstance* VMListWidget::getSelectedVM() const {
    auto current_item = m_list_widget->currentItem();
    if (!current_item) {
        return nullptr;
    }

    QString vm_id = current_item->data(Qt::UserRole).toString();
    return m_vm_manager->getVM(vm_id.toStdString());
}

void VMListWidget::refreshVMList() {
    populateVMList();
}

void VMListWidget::onItemSelectionChanged() {
    emit selectionChanged();
}

void VMListWidget::onItemDoubleClicked(QListWidgetItem* item) {
    Q_UNUSED(item)

    auto selected_vm = getSelectedVM();
    if (selected_vm) {
        if (selected_vm->isStopped()) {
            m_vm_manager->startVM(selected_vm->getId());
        } else if (selected_vm->isRunning()) {
            m_vm_manager->stopVM(selected_vm->getId());
        }
    }
}

void VMListWidget::populateVMList() {
    m_list_widget->clear();

    auto vms = m_vm_manager->getAllVMs();
    for (auto* vm : vms) {
        auto* item = new QListWidgetItem();
        item->setText(QString("%1 (%2)")
                     .arg(QString::fromStdString(vm->getName()))
                     .arg(getVMStateText(vm->getState())));
        item->setIcon(getVMStateIcon(vm->getState()));
        item->setData(Qt::UserRole, QString::fromStdString(vm->getId()));

        m_list_widget->addItem(item);
    }
}

QString VMListWidget::getVMStateText(VMState state) const {
    switch (state) {
        case VMState::STOPPED: return "Stopped";
        case VMState::RUNNING: return "Running";
        case VMState::PAUSED: return "Paused";
        case VMState::CREATING: return "Creating";
        case VMState::DELETING: return "Deleting";
        case VMState::ERROR: return "Error";
        default: return "Unknown";
    }
}

QIcon VMListWidget::getVMStateIcon(VMState state) const {
    switch (state) {
        case VMState::STOPPED:
            return style()->standardIcon(QStyle::SP_MediaStop);
        case VMState::RUNNING:
            return style()->standardIcon(QStyle::SP_MediaPlay);
        case VMState::PAUSED:
            return style()->standardIcon(QStyle::SP_MediaPause);
        case VMState::CREATING:
        case VMState::DELETING:
            return style()->standardIcon(QStyle::SP_BrowserReload);
        case VMState::ERROR:
            return style()->standardIcon(QStyle::SP_MessageBoxCritical);
        default:
            return QIcon();
    }
}
}