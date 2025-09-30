#pragma once

#include "vm/vm_instance.h"
#include <QWidget>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>

namespace SpinUpVM {

class VMManager;

class VMListWidget : public QWidget {
    Q_OBJECT

public:
    explicit VMListWidget(VMManager* vm_manager, QWidget* parent = nullptr);

    VMInstance* getSelectedVM() const;
    void refreshVMList();

signals:
    void selectionChanged();

private slots:
    void onItemSelectionChanged();
    void onItemDoubleClicked(QListWidgetItem* item);

private:
    void populateVMList();
    QString getVMStateText(VMState state) const;
    QIcon getVMStateIcon(VMState state) const;

    VMManager* m_vm_manager;
    QListWidget* m_list_widget;
    QVBoxLayout* m_layout;
};

}