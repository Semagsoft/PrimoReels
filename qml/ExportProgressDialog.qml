import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Export progress dialog. Pure UI: binds to exportProgress for the progress bar
// and emits cancelRequested when the user cancels. Main.qml owns showing/hiding
// (driven by isExporting) and the cancel action.
Dialog {
    id: exportProgressDialog
    objectName: "exportProgressDialog"
    title: qsTr("Exporting Sequence")
    modal: true
    closePolicy: Popup.NoAutoClose
    anchors.centerIn: parent
    implicitWidth: 360
    implicitHeight: 180

    // Progress of the running export job, 0.0 .. 1.0. Set by Main.qml.
    property double progress: 0.0

    // Emitted when the user clicks Cancel.
    signal cancelRequested()

    ColumnLayout {
        spacing: 10

        Label {
            Layout.fillWidth: true
            text: qsTr("Rendering timeline to MP4…")
            color: "#ffffff"
            font.pointSize: 10
            wrapMode: Text.WordWrap
        }
        ProgressBar {
            Layout.fillWidth: true
            from: 0
            to: 1
            value: exportProgressDialog.progress
            Accessible.role: Accessible.ProgressBar
            Accessible.name: qsTr("Export progress")
            Accessible.description: qsTr("%1 percent exported").arg(Math.round(exportProgressDialog.progress * 100))
        }
        Button {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Cancel")
            Accessible.name: qsTr("Cancel export")
            onClicked: exportProgressDialog.cancelRequested()
        }
    }
}
