#pragma once

#include <QString>
#include <QStringList>

namespace SpinUpVM {

class SystemUtils {
public:
    SystemUtils();

    static bool isQemuInstalled();
    static bool isKvmAvailable();
    static bool checkVirtualizationSupport();

    static QString getSystemInfo();
    static QString getQemuVersion();

    static bool createDirectory(const QString& path);
    static bool removeDirectory(const QString& path);
    static bool fileExists(const QString& path);
    static qint64 getFileSize(const QString& path);

    static QString getConfigDirectory();
    static QString getDataDirectory();
    static QString getCacheDirectory();

    static qint64 getAvailableDiskSpace(const QString& path);
    static qint64 getTotalDiskSpace(const QString& path);

    static bool executeCommand(const QString& command, const QStringList& arguments = QStringList());
    static QString executeCommandWithOutput(const QString& command, const QStringList& arguments = QStringList());

    static bool isProcessRunning(const QString& processName);
    static QStringList getRunningProcesses();
};

}