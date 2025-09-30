#include "utils/network_utils.h"
#include <QNetworkInterface>
#include <QHostInfo>
#include <QTcpSocket>
#include <QTimer>
#include <QRandomGenerator>

namespace SpinUpVM {

NetworkUtils::NetworkUtils() {
}

QStringList NetworkUtils::getAvailableNetworkInterfaces() {
    QStringList interfaces;
    const auto allInterfaces = QNetworkInterface::allInterfaces();

    for (const auto& interface : allInterfaces) {
        if (interface.flags().testFlag(QNetworkInterface::IsUp) &&
            !interface.flags().testFlag(QNetworkInterface::IsLoopBack)) {
            interfaces << interface.name();
        }
    }

    return interfaces;
}

QString NetworkUtils::getDefaultNetworkInterface() {
    const auto interfaces = getAvailableNetworkInterfaces();
    if (!interfaces.isEmpty()) {
        return interfaces.first();
    }
    return QString();
}

QStringList NetworkUtils::getLocalIPAddresses() {
    QStringList addresses;
    const auto allInterfaces = QNetworkInterface::allInterfaces();

    for (const auto& interface : allInterfaces) {
        if (interface.flags().testFlag(QNetworkInterface::IsUp) &&
            !interface.flags().testFlag(QNetworkInterface::IsLoopBack)) {

            const auto entries = interface.addressEntries();
            for (const auto& entry : entries) {
                if (entry.ip().protocol() == QAbstractSocket::IPv4Protocol) {
                    addresses << entry.ip().toString();
                }
            }
        }
    }

    return addresses;
}

bool NetworkUtils::isPortAvailable(int port, const QString& host) {
    QTcpSocket socket;
    socket.connectToHost(host, port);

    if (socket.waitForConnected(1000)) {
        socket.disconnectFromHost();
        return false;
    }

    return true;
}

int NetworkUtils::findAvailablePort(int startPort, int endPort) {
    for (int port = startPort; port <= endPort; ++port) {
        if (isPortAvailable(port)) {
            return port;
        }
    }
    return -1;
}

bool NetworkUtils::pingHost(const QString& host, int timeout) {
    QTcpSocket socket;
    socket.connectToHost(host, 80);
    return socket.waitForConnected(timeout);
}

QString NetworkUtils::getHostname() {
    return QHostInfo::localHostName();
}

QStringList NetworkUtils::resolveDomainName(const QString& domain) {
    QStringList addresses;
    QHostInfo info = QHostInfo::fromName(domain);

    if (info.error() == QHostInfo::NoError) {
        const auto hostAddresses = info.addresses();
        for (const auto& address : hostAddresses) {
            if (address.protocol() == QAbstractSocket::IPv4Protocol) {
                addresses << address.toString();
            }
        }
    }

    return addresses;
}

QString NetworkUtils::generateMacAddress() {
    QString mac = "52:54:00:";

    for (int i = 0; i < 3; ++i) {
        if (i > 0) mac += ":";
        int byte = QRandomGenerator::global()->bounded(256);
        mac += QString("%1").arg(byte, 2, 16, QChar('0'));
    }

    return mac.toUpper();
}

bool NetworkUtils::isValidIPAddress(const QString& address) {
    QHostAddress hostAddr(address);
    return !hostAddr.isNull();
}

bool NetworkUtils::isValidMacAddress(const QString& mac) {
    QRegularExpression regex("^([0-9A-Fa-f]{2}[:-]){5}([0-9A-Fa-f]{2})$");
    return regex.match(mac).hasMatch();
}

QString NetworkUtils::formatBytes(qint64 bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unitIndex = 0;
    double size = bytes;

    while (size >= 1024 && unitIndex < 4) {
        size /= 1024;
        unitIndex++;
    }

    return QString("%1 %2").arg(size, 0, 'f', 2).arg(units[unitIndex]);
}

}