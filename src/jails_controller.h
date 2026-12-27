#pragma once

#include "backend/jail_backend.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <memory>

class QThread;

class JailsController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("JailsController is provided as an initial property from C++.")

    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(bool demoMode READ demoMode CONSTANT)
    Q_PROPERTY(bool startDark READ startDark CONSTANT)
    Q_PROPERTY(QString initialTab READ initialTab CONSTANT)

    Q_PROPERTY(QString osRelease READ osRelease NOTIFY snapshotChanged)
    Q_PROPERTY(QString managersSummary READ managersSummary NOTIFY snapshotChanged)
    Q_PROPERTY(bool rctlEnabled READ rctlEnabled NOTIFY snapshotChanged)
    Q_PROPERTY(QString terminalTool READ terminalTool NOTIFY snapshotChanged)
    Q_PROPERTY(bool terminalAvailable READ terminalAvailable NOTIFY snapshotChanged)
    Q_PROPERTY(bool linuxDevMode READ linuxDevMode NOTIFY snapshotChanged)

    Q_PROPERTY(int totalCount READ totalCount NOTIFY snapshotChanged)
    Q_PROPERTY(int runningCount READ runningCount NOTIFY snapshotChanged)
    Q_PROPERTY(int stoppedCount READ stoppedCount NOTIFY snapshotChanged)

    Q_PROPERTY(QString filterMode READ filterMode WRITE setFilterMode NOTIFY filterChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY filterChanged)
    Q_PROPERTY(QVariantList filteredJails READ filteredJails NOTIFY filterChanged)

    Q_PROPERTY(QString selectedJailName READ selectedJailName NOTIFY selectionChanged)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap selectedJail READ selectedJail NOTIFY selectionChanged)

    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    // loaded: the first reading arrived; loading: a reading is under way
    // (jls, zfs, sysrc, ps and rctl run off the UI thread).
    Q_PROPERTY(bool loaded READ loaded NOTIFY loadingChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    explicit JailsController(std::unique_ptr<freesbee::jails::JailBackend> backend,
                             bool startDark = false,
                             const QString &initialTab = QStringLiteral("overview"),
                             const QString &initialJail = {},
                             QObject *parent = nullptr);
    ~JailsController() override;

    QString appVersion() const;
    bool demoMode() const { return m_backend && m_backend->isDemo(); }
    bool startDark() const { return m_startDark; }
    QString initialTab() const { return m_initialTab; }

    QString osRelease() const { return m_snapshot.osRelease; }
    QString managersSummary() const { return m_snapshot.managersSummary; }
    bool rctlEnabled() const { return m_snapshot.rctlEnabled; }
    QString terminalTool() const { return m_snapshot.terminalTool; }
    bool terminalAvailable() const { return m_snapshot.terminalAvailable; }
    bool linuxDevMode() const { return m_snapshot.linuxDevMode; }

    int totalCount() const { return static_cast<int>(m_snapshot.jails.size()); }
    int runningCount() const { return m_runningCount; }
    int stoppedCount() const { return m_stoppedCount; }

    QString filterMode() const { return m_filterMode; }
    void setFilterMode(const QString &mode);

    QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString &query);

    QVariantList filteredJails() const { return m_filteredJails; }

    QString selectedJailName() const { return m_selectedJailName; }
    bool hasSelection() const { return !m_selectedJailMap.isEmpty(); }
    QVariantMap selectedJail() const { return m_selectedJailMap; }

    QString statusMessage() const { return m_statusMessage; }
    bool loaded() const { return m_loaded; }
    bool loading() const { return m_loading; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void selectJail(const QString &name);
    Q_INVOKABLE void openTerminal(const QString &jailName);
    Q_INVOKABLE void openInDisks(const QString &zfsDataset);
    Q_INVOKABLE void openExternalUrl(const QString &url);
    Q_INVOKABLE void clearStatusMessage();

signals:
    void snapshotChanged();
    void filterChanged();
    void selectionChanged();
    void statusMessageChanged();
    void loadingChanged();

private:
    QVariantMap buildJailMap(const freesbee::jails::JailInfo &j) const;
    void rebuildFiltered();
    void updateSelectionMap();
    void setStatus(const QString &msg);
    void apply(const freesbee::jails::JailHostSnapshot &snapshot);

    std::unique_ptr<freesbee::jails::JailBackend> m_backend;
    freesbee::jails::JailHostSnapshot m_snapshot;
    bool m_startDark = false;
    QString m_initialTab;
    QString m_initialJail;

    int m_runningCount = 0;
    int m_stoppedCount = 0;

    QString m_filterMode = QStringLiteral("all");
    QString m_searchQuery;
    QVariantList m_filteredJails;

    QString m_selectedJailName;
    QVariantMap m_selectedJailMap;
    QString m_statusMessage;
    bool m_loaded = false;
    bool m_loading = false;
    QPointer<QThread> m_worker;
};
