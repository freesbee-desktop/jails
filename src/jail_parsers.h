#pragma once

#include "jail_types.h"

#include <QHash>
#include <QSet>
#include <QString>
#include <QVector>

namespace freesbee::jails {

QString formatBytes(quint64 bytes);     // locale-aware: "4,2 GiB" in pt_BR
QString formatPercent(double percent); // locale-aware: "1,8%" in pt_BR

// How a jail's files are laid out, shown in the Release card.
QString thinJailLabel();     // shares a read-only base (nullfs)
QString thickJailLabel();    // a full copy of the base system
QString standardJailLabel(); // anything else
// A Bastille jail is thin when its fstab mounts a release from
// /usr/local/bastille/releases/ (Bastille writes an fstab for every jail).
bool isBastilleThinFstab(const QString &fstab);
// Sums the jail's processes (ps -J): usage without root when rctl says no.
void applyProcessTotals(JailInfo &jail);
// rctl -l jail:<name> (raw numbers): the memoryuse limit, if any.
bool parseRctlMemoryLimit(const QString &output, quint64 *limitBytesOut);
QString sanitizeText(const QString &raw, int maxLength = 256);
QString sanitizeMultilineConfig(const QString &raw, int maxBytes = 16384);

bool isValidJailName(const QString &name);
bool isSafeExternalUrl(const QString &url);
bool isSafeConfigFilePath(const QString &path);

QString detectJailOwnerFromPath(const QString &path);

// Parsers for FreeBSD system commands & configs
QVector<JailInfo> parseJlsOutput(const QString &output);
QVector<JailInfo> parseJailConf(const QString &content,
                                const QString &ownerHint,
                                const QString &configPath);
QVector<JailProcessInfo> parsePsJailOutput(const QString &output);
bool parseRctlUsage(const QString &output, double *cpuPercentOut, quint64 *memoryBytesOut);
QHash<QString, QString> parseZfsMountMap(const QString &output);

void mergeAndEnrichJails(QVector<JailInfo> &runningJails,
                         const QVector<JailInfo> &configuredJails,
                         const QHash<QString, QString> &zfsMounts,
                         const QSet<QString> &autostartNames);

} // namespace freesbee::jails
