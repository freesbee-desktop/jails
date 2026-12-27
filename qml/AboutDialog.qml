pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Freesbee.UI
import Freesbee.Jails

Dialog {
    id: root

    required property JailsController controller

    title: qsTr("About Jails")

    ColumnLayout {
        width: parent.width
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            Image {
                Layout.preferredWidth: 56
                Layout.preferredHeight: 56
                source: "qrc:/qt/qml/Freesbee/Jails/assets/icons/freesbee-jails.svg"
                sourceSize: Qt.size(112, 112)
                fillMode: Image.PreserveAspectFit
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                RowLayout {
                    spacing: 8

                    Text {
                        text: qsTr("Jails")
                        font.family: Theme.fontFamily
                        font.pixelSize: 18
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }

                    Badge {
                        pill: true
                        text: "v" + root.controller.appVersion
                        colorScheme: Badge.Color.Default
                    }
                }

                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Inspect FreeBSD jails, networks, ZFS datasets, and processes on Freesbee.")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.textSm
                    color: Theme.textSecondary
                }
            }
        }

        Divider { Layout.fillWidth: true }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 12
            rowSpacing: 8

            Text {
                text: qsTr("Copyright")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: qsTr("© 2026 Adjamilton Junior")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                color: Theme.textPrimary
            }

            Text {
                text: qsTr("License")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: qsTr("BSD-2-Clause")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                color: Theme.textPrimary
            }

            Text {
                text: qsTr("Built with")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                font.weight: Font.DemiBold
                color: Theme.textSecondary
            }
            Text {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                text: "FreesbeeUI · Mahina · Qt 6"
                font.family: Theme.fontFamily
                font.pixelSize: Theme.textSm
                color: Theme.textPrimary
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Item { Layout.fillWidth: true }

            Button {
                text: qsTr("GitHub")
                iconName: Icons.arrowSquareOut
                variant: Button.Variant.Ghost
                size: Button.Size.Sm
                onClicked: root.controller.openExternalUrl("https://github.com/freesbee-desktop/jails")
            }

            Button {
                text: qsTr("Close")
                variant: Button.Variant.Filled
                size: Button.Size.Sm
                onClicked: root.close()
            }
        }
    }
}
