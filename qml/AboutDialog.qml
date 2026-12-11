import QtQuick
import QtQuick.Dialogs

// About PrimoReels dialog. Self-contained; no external dependencies.
MessageDialog {
    id: aboutDialog
    objectName: "aboutDialog"
    title: qsTr("About PrimoReels")
    text: qsTr("PrimoReels - Modern Video Editor\nVersion 0.1.0\n\nBuilt with Qt Quick, C++17 and FFmpeg.")
    buttons: MessageDialog.Ok
}
