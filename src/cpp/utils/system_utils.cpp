#include "utils/system_utils.h"
#include <QProcess>
#include <QDir>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QSysInfo>
#include <QDebug>

namespace SpinUpVM {

SystemUtils::SystemUtils() {
}

bool SystemUtils::isQemuInstalled() {
    QProcess process;
    process.start("qemu-system-x86_64", QStringList() << "--version");
    process.waitForFinished(3000);
    return process.exitCode() == 0;
}

bool SystemUtils::isKvmAvailable() {
    QProcess process;
    process.start("kvm-ok");
    process.waitForFinished(3000);
    return process.exitCode() == 0;
}

bool SystemUtils::checkVirtualizationSupport() {
    QProcess process;
    process.start("grep", QStringList() << "-E" << "(vmx|svm)" << "/proc/cpuinfo");
    process.waitForFinished(3000);
    return process.exitCode() == 0;
}

QString SystemUtils::getSystemInfo() {
    QString info;
    info += QString("OS: %1\n").arg(QSysInfo::prettyProductName());
    info += QString("Kernel: %1\n").arg(QSysInfo::kernelVersion());
    info += QString("Architecture: %1\n").arg(QSysInfo::currentCpuArchitecture());

    return info;
}

QString SystemUtils::getQemuVersion() {
    QProcess process;
    process.start("qemu-system-x86_64", QStringList() << "--version");
    process.waitForFinished(3000);

    if (process.exitCode() == 0) {
        QString output = process.readAllStandardOutput();
        return output.split('\n').first();
    }

    return "QEMU not found";
}

bool SystemUtils::createDirectory(const QString& path) {
    QDir dir;
    return dir.mkpath(path);
}

bool SystemUtils::removeDirectory(const QString& path) {
    QDir dir(path);
    return dir.removeRecursively();
}

bool SystemUtils::fileExists(const QString& path) {
    return QFile::exists(path);
}

qint64 SystemUtils::getFileSize(const QString& path) {
    QFileInfo info(path);
    return info.size();
}

QString SystemUtils::getConfigDirectory() {
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
}

QString SystemUtils::getDataDirectory() {
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString SystemUtils::getCacheDirectory() {
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
}

qint64 SystemUtils::getAvailableDiskSpace(const QString& path) {
    QStorageInfo storage(path);
    return storage.bytesAvailable();
}

qint64 SystemUtils::getTotalDiskSpace(const QString& path) {
    QStorageInfo storage(path);
    return storage.bytesTotal();
}

bool SystemUtils::executeCommand(const QString& command, const QStringList& arguments) {
    QProcess process;
    process.start(command, arguments);
    process.waitForFinished(30000);
    return process.exitCode() == 0;
}

QString SystemUtils::executeCommandWithOutput(const QString& command, const QStringList& arguments) {
    QProcess process;
    process.start(command, arguments);
    process.waitForFinished(30000);

    if (process.exitCode() == 0) {
        return process.readAllStandardOutput();
    }

    return QString();
}

bool SystemUtils::isProcessRunning(const QString& processName) {
    QProcess process;
    process.start("pgrep", QStringList() << processName);
    process.waitForFinished(3000);
    return process.exitCode() == 0;
}

QStringList SystemUtils::getRunningProcesses() {
    QProcess process;
    process.start("ps", QStringList() << "aux");
    process.waitForFinished(3000);

    QStringList processes;
    if (process.exitCode() == 0) {
        QString output = process.readAllStandardOutput();
        processes = output.split('\n');
    }

    return processes;
}

}