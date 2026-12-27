pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Jails

Item {
    id: root

    required property JailsController controller

    signal quitRequested()
    signal aboutRequested()

    property string activeTab: root.controller.initialTab

    readonly property color greenPillBg: Theme.dark ? Qt.rgba(52 / 255, 211 / 255, 153 / 255, 0.16) : Theme.successSubtle
    readonly property color greenPillFg: Theme.dark ? "#6EE7B7" : "#047857"
    readonly property color cyanPillBg: Theme.dark ? Qt.rgba(56 / 255, 189 / 255, 248 / 255, 0.16) : Theme.infoSubtle
    readonly property color cyanPillFg: Theme.dark ? "#7DD3FC" : "#0369A1"
    readonly property color amberPillBg: Theme.dark ? Qt.rgba(245 / 255, 196 / 255, 0, 0.18) : Qt.rgba(217 / 255, 119 / 255, 6 / 255, 0.14)
    readonly property color amberPillFg: Theme.dark ? "#FACC15" : "#B45309"

    readonly property var windowMenus: [
        {
            label: qsTr("File"),
            items: [
                {
                    label: qsTr("Refresh"),
                    shortcut: "Ctrl+R",
                    action: function() { root.controller.refresh() }
                },
                { separator: true },
                {
                    label: qsTr("Quit"),
                    shortcut: "Ctrl+Q",
                    action: function() { root.quitRequested() }
                }
            ]
        },
        {
            label: qsTr("View"),
            items: [
                {
                    label: qsTr("Overview"),
                    shortcut: "Ctrl+1",
                    action: function() { root.activeTab = "overview" }
                },
                {
                    label: qsTr("Processes"),
                    shortcut: "Ctrl+2",
                    action: function() { root.activeTab = "processes" }
                },
                {
                    label: qsTr("jail.conf"),
                    shortcut: "Ctrl+3",
                    action: function() { root.activeTab = "config" }
                },
                { separator: true },
                {
                    label: Theme.dark ? qsTr("Light Mode") : qsTr("Dark Mode"),
                    action: function() { Theme.dark = !Theme.dark }
                }
            ]
        },
        {
            label: qsTr("Help"),
            items: [
                {
                    label: qsTr("About Jails"),
                    action: function() { root.aboutRequested() }
                }
            ]
        }
    ]

    // Keyboard shortcuts
    Shortcut { sequence: "Ctrl+F"; onActivated: searchField.forceActiveFocus() }
    Shortcut { sequence: "Ctrl+1"; onActivated: root.activeTab = "overview" }
    Shortcut { sequence: "Ctrl+2"; onActivated: root.activeTab = "processes" }
    Shortcut { sequence: "Ctrl+3"; onActivated: root.activeTab = "config" }
    Shortcut { sequence: "Ctrl+R"; onActivated: root.controller.refresh() }
    Shortcut { sequence: "F5"; onActivated: root.controller.refresh() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: root.quitRequested() }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // ---------------------------------------------------------------- Sidebar (248px)
        Rectangle {
            Layout.preferredWidth: 248
            Layout.minimumWidth: 248
            Layout.maximumWidth: 248
            Layout.fillHeight: true
            color: Theme.panel

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                // Search field
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 34
                    radius: Theme.radiusMd
                    color: Theme.surface
                    border.color: searchField.activeFocus ? Theme.primary : Theme.border
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        spacing: 6

                        Icon {
                            name: Icons.magnifyingGlass
                            size: 14
                            color: Theme.textDisabled
                        }

                        TextInput {
                            id: searchField
                            Layout.fillWidth: true
                            color: Theme.textPrimary
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textSm
                            clip: true
                            selectByMouse: true
                            onTextChanged: root.controller.searchQuery = text

                            Text {
                                anchors.fill: parent
                                verticalAlignment: Text.AlignVCenter
                                text: qsTr("Filter jails…")
                                visible: searchField.text.length === 0
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textSm
                                color: Theme.textDisabled
                            }
                        }
                    }
                }

                // Filter pills: All / Running / Stopped
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4

                    Repeater {
                        model: [
                            { id: "all",     label: qsTr("All %1").arg(root.controller.totalCount) },
                            { id: "running", label: qsTr("Running %1").arg(root.controller.runningCount) },
                            { id: "stopped", label: qsTr("Stopped %1").arg(root.controller.stoppedCount) }
                        ]

                        delegate: Rectangle {
                            id: fPill
                            required property var modelData
                            readonly property bool active: root.controller.filterMode === String(modelData.id)

                            Layout.preferredWidth: fLbl.implicitWidth + 14
                            Layout.preferredHeight: 24
                            radius: Theme.radiusSm
                            color: active ? Theme.primarySubtle : (fHover.hovered ? Theme.hover : "transparent")
                            border.color: active ? Theme.primary : "transparent"
                            border.width: active ? 1 : 0

                            Text {
                                id: fLbl
                                anchors.centerIn: parent
                                text: String(fPill.modelData.label)
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                font.weight: fPill.active ? Font.DemiBold : Font.Normal
                                color: fPill.active ? Theme.primary : Theme.textSecondary
                            }

                            HoverHandler { id: fHover; cursorShape: Qt.PointingHandCursor }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.controller.filterMode = String(fPill.modelData.id)
                            }
                        }
                    }

                    Item { Layout.fillWidth: true }
                }

                // Jail list
                ListView {
                    id: jailList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 6
                    model: root.controller.filteredJails
                    boundsBehavior: Flickable.StopAtBounds

                    delegate: Item {
                        id: jItem
                        required property var modelData
                        readonly property bool selected: String(modelData.name) === root.controller.selectedJailName
                        readonly property bool running: Boolean(modelData.running)

                        width: jailList.width
                        height: 68

                        Rectangle {
                            anchors.fill: parent
                            radius: Theme.radiusMd
                            color: jItem.selected ? Theme.primarySubtle
                                 : jHover.hovered ? Theme.hover : "transparent"
                            border.color: jItem.selected ? Theme.primary : "transparent"
                            border.width: jItem.selected ? (Theme.dark ? 2 : 1) : 0

                            Rectangle {
                                visible: jItem.selected
                                anchors.left: parent.left
                                anchors.verticalCenter: parent.verticalCenter
                                width: 3
                                height: parent.height - 20
                                radius: 2
                                color: Theme.primary
                            }
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 10
                            anchors.topMargin: 8
                            anchors.bottomMargin: 8
                            spacing: 2

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 7

                                Rectangle {
                                    Layout.preferredWidth: 8
                                    Layout.preferredHeight: 8
                                    radius: 4
                                    color: jItem.running ? Theme.success : Theme.textDisabled
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: String(jItem.modelData.name)
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 13
                                    font.weight: Font.Bold
                                    color: jItem.selected ? Theme.primary : Theme.textPrimary
                                }

                                Rectangle {
                                    Layout.preferredWidth: ownLbl.implicitWidth + 10
                                    Layout.preferredHeight: 18
                                    radius: 5
                                    color: Boolean(jItem.modelData.isBastille) ? root.cyanPillBg : Theme.surfaceVariant

                                    Text {
                                        id: ownLbl
                                        anchors.centerIn: parent
                                        text: String(jItem.modelData.owner)
                                        textFormat: Text.PlainText
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 10
                                        font.weight: Font.DemiBold
                                        color: Boolean(jItem.modelData.isBastille) ? root.cyanPillFg : Theme.textSecondary
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true
                                Layout.leftMargin: 15
                                text: String(jItem.modelData.sidebarSubline)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 11
                                color: Theme.textSecondary
                            }

                            Text {
                                Layout.fillWidth: true
                                Layout.leftMargin: 15
                                text: String(jItem.modelData.osRelease)
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                color: Theme.textDisabled
                            }
                        }

                        HoverHandler { id: jHover; cursorShape: Qt.PointingHandCursor }
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.controller.selectJail(String(jItem.modelData.name))
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: jailList.count === 0
                        text: root.controller.totalCount === 0
                            ? qsTr("No jails configured")
                            : qsTr("No matching jails")
                        font.family: Theme.fontFamily
                        font.pixelSize: Theme.textSm
                        color: Theme.textDisabled
                    }
                }

                Divider { Layout.fillWidth: true }

                // Sidebar Host Footer
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 3

                    Text {
                        Layout.fillWidth: true
                        text: root.controller.osRelease
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                    }

                    Text {
                        Layout.fillWidth: true
                        text: root.controller.managersSummary
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.family: Theme.fontFamily
                        font.pixelSize: 11
                        color: Theme.textSecondary
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        Rectangle {
                            visible: root.controller.runningCount > 0
                            Layout.preferredWidth: 7
                            Layout.preferredHeight: 7
                            radius: 4
                            color: Theme.success
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.controller.totalCount === 0
                                ? qsTr("0 jails")
                                : qsTr("%n running", "", root.controller.runningCount)
                                    + " · " + qsTr("%n stopped", "", root.controller.stoppedCount)
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.family: Theme.fontFamily
                            font.pixelSize: 11
                            color: root.controller.runningCount > 0 ? root.greenPillFg : Theme.textDisabled
                        }
                    }
                }
            }

            Rectangle {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                width: 1
                color: Theme.border
            }
        }

        // ---------------------------------------------------------------- Right Detail Pane
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            readonly property var jail: root.controller.selectedJail
            readonly property var procs: jail.processes ? jail.processes : []

            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                anchors.topMargin: 16
                anchors.bottomMargin: 16
                spacing: 12

                // Status banner (demo feedback or error message)
                Rectangle {
                    visible: root.controller.statusMessage !== ""
                    Layout.fillWidth: true
                    Layout.preferredHeight: 36
                    radius: Theme.radiusMd
                    color: Theme.surface
                    border.color: Theme.primary
                    border.width: 1

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 8
                        spacing: 8

                        Icon {
                            name: Icons.info
                            size: 15
                            color: Theme.primary
                        }

                        Text {
                            Layout.fillWidth: true
                            text: root.controller.statusMessage
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.textXs
                            color: Theme.textPrimary
                        }

                        Button {
                            text: qsTr("Dismiss")
                            variant: Button.Variant.Ghost
                            size: Button.Size.Sm
                            onClicked: root.controller.clearStatusMessage()
                        }
                    }
                }

                // ---------------- Empty state when system has no jails
                ColumnLayout {
                    visible: !root.controller.hasSelection
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 14

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Text {
                            text: qsTr("Jails")
                            font.family: Theme.fontFamily
                            font.pixelSize: 18
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }

                        Badge {
                            visible: root.controller.demoMode
                            pill: true
                            text: qsTr("Demo")
                            colorScheme: Badge.Color.Primary
                        }

                        Item { Layout.fillWidth: true }

                        Button {
                            text: qsTr("Refresh")
                            iconName: Icons.arrowClockwise
                            variant: Button.Variant.Neutral
                            size: Button.Size.Sm
                            enabled: !root.controller.loading
                            onClicked: root.controller.refresh()
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 248
                        radius: Theme.radiusLg
                        color: Theme.surface
                        border.color: Theme.border
                        border.width: 1

                        ColumnLayout {
                            anchors.centerIn: parent
                            width: Math.min(parent.width - 48, 520)
                            spacing: 10

                            Icon {
                                Layout.alignment: Qt.AlignHCenter
                                name: Icons.cube
                                size: 36
                                color: Theme.textDisabled
                            }

                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: root.controller.totalCount === 0
                                    ? qsTr("No Jails Found on This System")
                                    : qsTr("No Jails Match Your Filter")
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textLg
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }

                            Text {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                wrapMode: Text.WordWrap
                                text: root.controller.linuxDevMode
                                    ? qsTr("FreeBSD jails require a FreeBSD host. Run freesbee-jails --demo to preview the full interface.")
                                    : (root.controller.totalCount === 0
                                        ? qsTr("Jails lists running jails (jls) and stopped configurations from jail.conf, Bastille, or AppJail.")
                                        : qsTr("Clear the search filter or switch to All to view your configured jails."))
                                font.family: Theme.fontFamily
                                font.pixelSize: Theme.textSm
                                color: Theme.textSecondary
                            }

                            Rectangle {
                                visible: root.controller.totalCount === 0 && !root.controller.linuxDevMode
                                Layout.alignment: Qt.AlignHCenter
                                Layout.preferredWidth: cmdHint.implicitWidth + 24
                                Layout.preferredHeight: 30
                                radius: Theme.radiusSm
                                color: Theme.panel
                                border.color: Theme.border
                                border.width: 1

                                Text {
                                    id: cmdHint
                                    anchors.centerIn: parent
                                    text: qsTr("To get started with Bastille:  pkg install bastille && bastille setup")
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 11
                                    color: root.cyanPillFg
                                }
                            }

                            Button {
                                visible: root.controller.totalCount === 0
                                Layout.alignment: Qt.AlignHCenter
                                text: qsTr("FreeBSD Handbook: Jails")
                                iconName: Icons.bookOpen
                                variant: Button.Variant.Ghost
                                size: Button.Size.Sm
                                onClicked: root.controller.openExternalUrl("https://docs.freebsd.org/en/books/handbook/jails/")
                            }
                        }
                    }

                    Item { Layout.fillHeight: true }
                }

                // ---------------- Populated detail workspace
                ColumnLayout {
                    id: detailPane
                    visible: root.controller.hasSelection
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 12

                    readonly property var jail: root.controller.selectedJail
                    readonly property var procs: jail.processes ? jail.processes : []
                    readonly property bool running: Boolean(jail.running)

                    // Header bar
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            text: String(detailPane.jail.name ?? "")
                            textFormat: Text.PlainText
                            font.family: Theme.fontFamily
                            font.pixelSize: 18
                            font.weight: Font.DemiBold
                            color: Theme.textPrimary
                        }

                        Rectangle {
                            Layout.preferredWidth: stLbl.implicitWidth + 14
                            Layout.preferredHeight: 20
                            radius: 5
                            color: detailPane.running ? root.greenPillBg : Theme.surfaceVariant

                            Text {
                                id: stLbl
                                anchors.centerIn: parent
                                text: detailPane.running ? qsTr("Running") : qsTr("Stopped")
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: detailPane.running ? root.greenPillFg : Theme.textSecondary
                            }
                        }

                        Rectangle {
                            visible: detailPane.running
                            Layout.preferredWidth: jidLbl.implicitWidth + 12
                            Layout.preferredHeight: 20
                            radius: 5
                            color: Theme.surfaceVariant

                            Text {
                                id: jidLbl
                                anchors.centerIn: parent
                                text: String(detailPane.jail.jidText ?? "")
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamilyMono
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.textSecondary
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: mgrLbl.implicitWidth + 12
                            Layout.preferredHeight: 20
                            radius: 5
                            color: Boolean(detailPane.jail.isBastille) ? root.cyanPillBg : Theme.surfaceVariant

                            Text {
                                id: mgrLbl
                                anchors.centerIn: parent
                                text: String(detailPane.jail.owner ?? "")
                                textFormat: Text.PlainText
                                font.family: Theme.fontFamily
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Boolean(detailPane.jail.isBastille) ? root.cyanPillFg : Theme.textSecondary
                            }
                        }

                        Item { Layout.fillWidth: true }

                        Button {
                            visible: root.controller.terminalAvailable && detailPane.running
                            text: qsTr("Open Terminal")
                            iconName: Icons.terminalWindow
                            variant: Button.Variant.Filled
                            size: Button.Size.Sm
                            onClicked: root.controller.openTerminal(String(detailPane.jail.name ?? ""))
                        }

                        Button {
                            visible: Boolean(detailPane.jail.hasZfsDataset)
                            text: qsTr("Open in Disks")
                            variant: Button.Variant.Neutral
                            size: Button.Size.Sm
                            onClicked: root.controller.openInDisks(String(detailPane.jail.zfsDataset ?? ""))
                        }

                        Button {
                            text: qsTr("Refresh")
                            iconName: Icons.arrowClockwise
                            variant: Button.Variant.Neutral
                            size: Button.Size.Sm
                            enabled: !root.controller.loading
                            onClicked: root.controller.refresh()
                        }
                    }

                    // 4 Summary Stat Cards
                    GridLayout {
                        Layout.fillWidth: true
                        columns: 4
                        columnSpacing: 10

                        // Network
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 74
                            radius: Theme.radiusMd
                            color: Theme.surface
                            border.color: Theme.border
                            border.width: 1

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 2

                                Text {
                                    text: qsTr("NETWORK")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Theme.textDisabled
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: String(detailPane.jail.shortIp ?? "—")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 14
                                    font.weight: Font.Bold
                                    color: root.cyanPillFg
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: String(detailPane.jail.networkSummary ?? "")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }
                            }
                        }

                        // Release
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 74
                            radius: Theme.radiusMd
                            color: Theme.surface
                            border.color: Theme.border
                            border.width: 1

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 2

                                Text {
                                    text: qsTr("RELEASE")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Theme.textDisabled
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: String(detailPane.jail.osRelease ?? "—")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 14
                                    font.weight: Font.Bold
                                    color: Theme.textPrimary
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: String(detailPane.jail.jailType ?? "")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }
                            }
                        }

                        // CPU (rctl)
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 74
                            radius: Theme.radiusMd
                            color: Theme.surface
                            border.color: Theme.border
                            border.width: 1

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 2

                                Text {
                                    text: detailPane.jail.statsSource === "ps" ? qsTr("CPU (PS)") : qsTr("CPU (RCTL)")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Theme.textDisabled
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: String(detailPane.jail.cpuText ?? "—")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 14
                                    font.weight: Font.Bold
                                    color: Boolean(detailPane.jail.rctlAvailable) ? Theme.primary : Theme.textDisabled
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: String(detailPane.jail.cpuSubtext ?? "")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }
                            }
                        }

                        // Memory (rctl)
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 74
                            radius: Theme.radiusMd
                            color: Theme.surface
                            border.color: Theme.border
                            border.width: 1

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 10
                                spacing: 2

                                Text {
                                    text: detailPane.jail.statsSource === "ps" ? qsTr("MEMORY (PS)") : qsTr("MEMORY (RCTL)")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Theme.textDisabled
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: String(detailPane.jail.memoryText ?? "—")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 14
                                    font.weight: Font.Bold
                                    color: Boolean(detailPane.jail.rctlAvailable) ? root.greenPillFg : Theme.textDisabled
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: String(detailPane.jail.memorySubtext ?? "")
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.family: Theme.fontFamily
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }
                            }
                        }
                    }

                    // Tab Bar
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        radius: Theme.radiusMd
                        color: Theme.panel
                        border.color: Theme.border
                        border.width: 1

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 4
                            anchors.rightMargin: 12
                            spacing: 4

                            Repeater {
                                model: [
                                    { id: "overview",  label: qsTr("Overview") },
                                    { id: "processes", label: qsTr("Processes (%1)").arg(Number(detailPane.jail.processCount ?? 0)) },
                                    { id: "config",    label: qsTr("jail.conf") }
                                ]

                                delegate: Rectangle {
                                    id: tBtn
                                    required property var modelData
                                    readonly property bool active: root.activeTab === String(modelData.id)

                                    Layout.preferredWidth: tLbl.implicitWidth + 24
                                    Layout.preferredHeight: 28
                                    radius: Theme.radiusSm
                                    color: active ? Theme.primarySubtle : (tHover.hovered ? Theme.hover : "transparent")
                                    border.color: active ? Theme.primary : "transparent"
                                    border.width: active ? 1 : 0

                                    Text {
                                        id: tLbl
                                        anchors.centerIn: parent
                                        text: String(tBtn.modelData.label)
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 11
                                        font.weight: tBtn.active ? Font.DemiBold : Font.Normal
                                        color: tBtn.active ? Theme.primary : Theme.textSecondary
                                    }

                                    HoverHandler { id: tHover; cursorShape: Qt.PointingHandCursor }
                                    MouseArea {
                                        anchors.fill: parent
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: root.activeTab = String(tBtn.modelData.id)
                                    }
                                }
                            }

                            Item { Layout.fillWidth: true }

                            Text {
                                text: qsTr("Starting, stopping and creating jails comes in a later version")
                                font.family: Theme.fontFamily
                                font.pixelSize: 11
                                color: Theme.textDisabled
                            }
                        }
                    }

                    // ---------------- Tab 0: Overview
                    Flickable {
                        visible: root.activeTab === "overview"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        contentWidth: width
                        contentHeight: overviewCol.implicitHeight + 4
                        boundsBehavior: Flickable.StopAtBounds

                        ColumnLayout {
                            id: overviewCol
                            width: parent.width
                            spacing: 12

                            // System & Storage card
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: sysCol.implicitHeight + 28
                                radius: Theme.radiusLg
                                color: Theme.surface
                                border.color: Theme.border
                                border.width: 1

                                ColumnLayout {
                                    id: sysCol
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.margins: 16
                                    spacing: 0

                                    Text {
                                        Layout.bottomMargin: 10
                                        text: qsTr("System & Storage")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                    }

                                    Repeater {
                                        model: [
                                            { k: qsTr("Hostname"),         v: String(detailPane.jail.hostname ?? "—") },
                                            { k: qsTr("Root Path"),        v: String(detailPane.jail.path ?? "—") },
                                            { k: qsTr("ZFS Dataset"),      v: String(detailPane.jail.zfsDataset ?? "") !== "" ? String(detailPane.jail.zfsDataset) : qsTr("Not on a dedicated ZFS dataset") },
                                            { k: qsTr("Manager / Origin"), v: String(detailPane.jail.managerBootText ?? "") }
                                        ]

                                        delegate: ColumnLayout {
                                            id: kvRow1
                                            required property var modelData
                                            Layout.fillWidth: true
                                            spacing: 0

                                            Divider { Layout.fillWidth: true }

                                            RowLayout {
                                                Layout.fillWidth: true
                                                Layout.preferredHeight: 32
                                                spacing: 12

                                                Text {
                                                    Layout.minimumWidth: 146
                                                    Layout.preferredWidth: 146
                                                    Layout.maximumWidth: 146
                                                    text: String(kvRow1.modelData.k)
                                                    font.family: Theme.fontFamily
                                                    font.pixelSize: 12
                                                    color: Theme.textSecondary
                                                }

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: String(kvRow1.modelData.v)
                                                    textFormat: Text.PlainText
                                                    elide: Text.ElideRight
                                                    font.family: Theme.fontFamilyMono
                                                    font.pixelSize: 12
                                                    color: Theme.textPrimary
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            // Network & Isolation card
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: netCol.implicitHeight + 28
                                radius: Theme.radiusLg
                                color: Theme.surface
                                border.color: Theme.border
                                border.width: 1

                                ColumnLayout {
                                    id: netCol
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.margins: 16
                                    spacing: 0

                                    Text {
                                        Layout.bottomMargin: 10
                                        text: qsTr("Network & Isolation")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                        color: Theme.textPrimary
                                    }

                                    Repeater {
                                        model: [
                                            { k: qsTr("IP Stack"),    v: String(detailPane.jail.ipStackDetail ?? "—") },
                                            { k: qsTr("Security"),    v: String(detailPane.jail.securityDetail ?? "—") },
                                            { k: qsTr("Permissions"), v: String(detailPane.jail.permissionsDetail ?? "—") }
                                        ]

                                        delegate: ColumnLayout {
                                            id: kvRow2
                                            required property var modelData
                                            Layout.fillWidth: true
                                            spacing: 0

                                            Divider { Layout.fillWidth: true }

                                            RowLayout {
                                                Layout.fillWidth: true
                                                Layout.preferredHeight: 32
                                                spacing: 12

                                                Text {
                                                    Layout.minimumWidth: 146
                                                    Layout.preferredWidth: 146
                                                    Layout.maximumWidth: 146
                                                    text: String(kvRow2.modelData.k)
                                                    font.family: Theme.fontFamily
                                                    font.pixelSize: 12
                                                    color: Theme.textSecondary
                                                }

                                                Text {
                                                    Layout.fillWidth: true
                                                    text: String(kvRow2.modelData.v)
                                                    textFormat: Text.PlainText
                                                    elide: Text.ElideRight
                                                    font.family: Theme.fontFamilyMono
                                                    font.pixelSize: 12
                                                    color: Theme.textPrimary
                                                }
                                            }
                                        }
                                    }
                                }
                            }

                            // Terminal readiness strip
                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 38
                                radius: Theme.radiusMd
                                color: Theme.panel
                                border.color: Theme.border
                                border.width: 1

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 12
                                    anchors.rightMargin: 12
                                    spacing: 8

                                    Rectangle {
                                        Layout.preferredWidth: 8
                                        Layout.preferredHeight: 8
                                        radius: 4
                                        color: root.controller.terminalAvailable ? Theme.success : Theme.warning
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        text: root.controller.terminalAvailable
                                            ? qsTr("Terminal ready via %1  ·  Opens freesbee-terminal with: %1 jexec %2 /bin/sh")
                                                .arg(root.controller.terminalTool)
                                                .arg(String(detailPane.jail.name ?? ""))
                                            : qsTr("Configure doas (/usr/local/etc/doas.conf) or sudo to allow jexec for direct terminal access.")
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 11
                                        color: Theme.textSecondary
                                    }
                                }
                            }
                        }
                    }

                    // ---------------- Tab 1: Processes
                    Rectangle {
                        visible: root.activeTab === "processes"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: Theme.radiusLg
                        color: Theme.surface
                        border.color: Theme.border
                        border.width: 1
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 34
                                color: Theme.surface

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14
                                    spacing: 10

                                    Text {
                                        Layout.minimumWidth: 64
                                        Layout.preferredWidth: 64
                                        Layout.maximumWidth: 64
                                        text: qsTr("PID")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                        color: Theme.textDisabled
                                    }
                                    Text {
                                        Layout.minimumWidth: 88
                                        Layout.preferredWidth: 88
                                        Layout.maximumWidth: 88
                                        text: qsTr("User")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                        color: Theme.textDisabled
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: qsTr("Command")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                        color: Theme.textDisabled
                                    }
                                    Text {
                                        Layout.minimumWidth: 62
                                        Layout.preferredWidth: 62
                                        Layout.maximumWidth: 62
                                        horizontalAlignment: Text.AlignRight
                                        text: qsTr("CPU")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                        color: Theme.textDisabled
                                    }
                                    Text {
                                        Layout.minimumWidth: 78
                                        Layout.preferredWidth: 78
                                        Layout.maximumWidth: 78
                                        horizontalAlignment: Text.AlignRight
                                        text: qsTr("Memory")
                                        font.family: Theme.fontFamily
                                        font.pixelSize: 11
                                        font.weight: Font.DemiBold
                                        color: Theme.textDisabled
                                    }
                                }

                                Divider {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.bottom: parent.bottom
                                }
                            }

                            ListView {
                                id: procList
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                model: detailPane.procs
                                boundsBehavior: Flickable.StopAtBounds

                                delegate: ColumnLayout {
                                    id: pRow
                                    required property var modelData
                                    width: procList.width
                                    spacing: 0

                                    RowLayout {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 36
                                        Layout.leftMargin: 14
                                        Layout.rightMargin: 14
                                        spacing: 10

                                        Text {
                                            Layout.minimumWidth: 64
                                            Layout.preferredWidth: 64
                                            Layout.maximumWidth: 64
                                            text: String(pRow.modelData.pid)
                                            textFormat: Text.PlainText
                                            font.family: Theme.fontFamilyMono
                                            font.pixelSize: 12
                                            color: Theme.textSecondary
                                        }
                                        Text {
                                            Layout.minimumWidth: 88
                                            Layout.preferredWidth: 88
                                            Layout.maximumWidth: 88
                                            text: String(pRow.modelData.user)
                                            textFormat: Text.PlainText
                                            elide: Text.ElideRight
                                            font.family: Theme.fontFamilyMono
                                            font.pixelSize: 12
                                            color: Theme.textSecondary
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            text: String(pRow.modelData.command)
                                            textFormat: Text.PlainText
                                            elide: Text.ElideRight
                                            font.family: Theme.fontFamilyMono
                                            font.pixelSize: 12
                                            color: Theme.textPrimary
                                        }
                                        Text {
                                            Layout.minimumWidth: 62
                                            Layout.preferredWidth: 62
                                            Layout.maximumWidth: 62
                                            horizontalAlignment: Text.AlignRight
                                            text: String(pRow.modelData.cpuText)
                                            textFormat: Text.PlainText
                                            font.family: Theme.fontFamilyMono
                                            font.pixelSize: 12
                                            color: Theme.primary
                                        }
                                        Text {
                                            Layout.minimumWidth: 78
                                            Layout.preferredWidth: 78
                                            Layout.maximumWidth: 78
                                            horizontalAlignment: Text.AlignRight
                                            text: String(pRow.modelData.memoryText)
                                            textFormat: Text.PlainText
                                            font.family: Theme.fontFamilyMono
                                            font.pixelSize: 12
                                            color: Theme.textPrimary
                                        }
                                    }

                                    Divider {
                                        Layout.fillWidth: true
                                        Layout.leftMargin: 14
                                        Layout.rightMargin: 14
                                    }
                                }

                                Text {
                                    anchors.centerIn: parent
                                    visible: procList.count === 0
                                    text: detailPane.running
                                        ? qsTr("No visible processes reported for this jail.")
                                        : qsTr("This jail is currently stopped.")
                                    font.family: Theme.fontFamily
                                    font.pixelSize: Theme.textSm
                                    color: Theme.textDisabled
                                }
                            }
                        }
                    }

                    // ---------------- Tab 2: jail.conf (Read-only)
                    Rectangle {
                        visible: root.activeTab === "config"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: Theme.radiusLg
                        color: Theme.surface
                        border.color: Theme.border
                        border.width: 1
                        clip: true

                        ColumnLayout {
                            anchors.fill: parent
                            spacing: 0

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 34
                                color: Theme.panel

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 14
                                    anchors.rightMargin: 14

                                    Text {
                                        Layout.fillWidth: true
                                        text: String(detailPane.jail.configPath ?? "") !== ""
                                            ? String(detailPane.jail.configPath)
                                            : qsTr("Configuration file unavailable")
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.family: Theme.fontFamilyMono
                                        font.pixelSize: 11
                                        color: Theme.textSecondary
                                    }
                                }

                                Divider {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.bottom: parent.bottom
                                }
                            }

                            Flickable {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                clip: true
                                contentWidth: width
                                contentHeight: Math.max(height, confText.implicitHeight + 28)
                                boundsBehavior: Flickable.StopAtBounds

                                Text {
                                    id: confText
                                    x: 16
                                    y: 14
                                    width: parent.width - 32
                                    wrapMode: Text.WrapAnywhere
                                    text: Boolean(detailPane.jail.hasConfigPreview)
                                        ? String(detailPane.jail.configPreview ?? "")
                                        : qsTr("No readable jail.conf file was found for this jail.")
                                    textFormat: Text.PlainText
                                    font.family: Theme.fontFamilyMono
                                    font.pixelSize: 12
                                    lineHeight: 1.35
                                    color: Boolean(detailPane.jail.hasConfigPreview) ? Theme.textPrimary : Theme.textDisabled
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Until the first reading arrives, rather than an empty list that would
    // claim there are no jails.
    Rectangle {
        anchors.fill: parent
        visible: !root.controller.loaded
        color: Theme.background

        Text {
            anchors.centerIn: parent
            text: qsTr("Reading jails…")
            textFormat: Text.PlainText
            font.family: Theme.fontFamily
            font.pixelSize: Theme.textSm
            color: Theme.textSecondary
        }
    }
}
