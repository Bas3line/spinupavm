#pragma once

#include <QString>
#include <QStringList>
#include <QRegularExpression>

namespace SpinUpVM {

class NetworkUtils {
public:
    NetworkUtils();

    static QStringList getAvailableNetworkInterfaces();
    static QString getDefaultNetworkInterface();
    static QStringList getLocalIPAddresses();

    static bool isPortAvailable(int port, const QString& host = "127.0.0.1");
    static int findAvailablePort(int startPort = 8000, int endPort = 9000);

    static bool pingHost(const QString& host, int timeout = 3000);
    static QString getHostname();
    static QStringList resolveDomainName(const QString& domain);

    static QString generateMacAddress();
    static bool isValidIPAddress(const QString& address);
    static bool isValidMacAddress(const QString& mac);

    static QString formatBytes(qint64 bytes);
};

}