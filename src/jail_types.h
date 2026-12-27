#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

namespace freesbee::jails {

struct JailProcessInfo {
    int pid = 0;
    QString user;
    QString command;
    double cpuPercent = 0.0;
    quint64 memoryBytes = 0;
};

struct JailInfo {
    QString name;
    int jid = -1;
    bool running = false;

    QString owner;         // Bastille, jail.conf, AppJail, iocage
    QString jailType;      // Thin (ZFS clone), Thick, Standard
    QString hostname;
    QString osRelease;
    QString path;
    QString zfsDataset;

    bool vnet = false;
    QString ip4;
    QString ip6;
    QString interfaceName;

    bool startAtBoot = false;
    int securelevel = -1;
    QString devfsRuleset;
    QStringList permissions;

    // CPU and memory come from rctl when it can be read (root only), else
    // from the sum of the jail's processes in ps.
    bool rctlAvailable = false;
    bool statsAvailable = false;
    double cpuPercent = 0.0;
    quint64 memoryBytes = 0;
    bool memoryLimitKnown = false; // read from rctl -l (root only)
    quint64 memoryLimitBytes = 0;

    QString configPath;
    QString configPreview;

    QVector<JailProcessInfo> processes;
};

struct JailHostSnapshot {
    QString osRelease;
    QString managersSummary;
    bool rctlEnabled = false;
    QString terminalTool;   // "doas", "sudo", or empty
    bool terminalAvailable = false;
    bool linuxDevMode = false;
    QVector<JailInfo> jails;
};

} // namespace freesbee::jails
