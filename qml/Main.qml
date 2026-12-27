pragma ComponentBehavior: Bound
import QtQuick
import Freesbee.UI
import Freesbee.Jails

FreesbeeWindow {
    id: win

    required property JailsController controller

    width: 960
    height: 634
    minimumWidth: 820
    minimumHeight: 540
    visible: true
    title: qsTr("Jails")
    appName: qsTr("Jails")
    helpPage: "jails"

    Component.onCompleted: {
        if (win.controller.startDark)
            Theme.dark = true
    }

    JailsView {
        id: view
        anchors.fill: parent
        controller: win.controller
        onQuitRequested: Qt.quit()
        onAboutRequested: aboutDialog.open()
    }

    menus: view.windowMenus

    AboutDialog {
        id: aboutDialog
        controller: win.controller
    }
}
