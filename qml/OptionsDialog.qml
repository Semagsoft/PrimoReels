import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Options dialog. Staged state: edited here, applied to live settings only on OK.
// Main.qml binds pendingZoom/pendingStartupMode/pendingClearRecents and applies
// them via the optionsApplied signal. Pure UI; no business logic.
Dialog {
    id: optionsDialog
    objectName: "optionsDialog"
    title: qsTr("Options")
    modal: true
    anchors.centerIn: parent
    implicitWidth: 380
    standardButtons: Dialog.Ok | Dialog.Cancel

    // Staged timeline zoom (10 .. 800). Bound from Main.qml on open.
    property real pendingZoom: 100
    // Staged startup mode: "new" or "last". Bound from Main.qml on open.
    property string pendingStartupMode: "new"
    // Staged clear-recents flag. Bound from Main.qml on open.
    property bool pendingClearRecents: false

    // Emitted on OK with the staged values. Main.qml applies them to appSettings.
    signal optionsApplied(real zoom, string startupMode, bool clearRecents)
    // Emitted when the user clicks "Reset Layout to Defaults". Main.qml
    // resets its own layout state and re-stages the zoom value.
    signal layoutResetRequested()

    onAccepted: optionsDialog.optionsApplied(pendingZoom, pendingStartupMode, pendingClearRecents)

    // Apply staged settings to the live state. Called directly by tests and
    // by Main.qml's onAccepted handler via the optionsApplied signal.
    function applyOptions() {
        optionsDialog.optionsApplied(pendingZoom, pendingStartupMode, pendingClearRecents)
    }

    ColumnLayout {
        spacing: 10

        Label {
            Layout.fillWidth: true
            text: qsTr("Timeline zoom")
            color: "#ffffff"
            font.pointSize: 10
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Slider {
                Layout.fillWidth: true
                from: 10
                to: 800
                value: optionsDialog.pendingZoom
                Accessible.name: qsTr("Timeline zoom")
                onMoved: optionsDialog.pendingZoom = value
            }
            SpinBox {
                from: 10
                to: 800
                value: Math.round(optionsDialog.pendingZoom)
                Accessible.name: qsTr("Timeline zoom value")
                // valueModified (not valueChanged): user edits only, so
                // binding updates from the slider never write back.
                onValueModified: optionsDialog.pendingZoom = value
            }
        }
        Button {
            Layout.fillWidth: true
            text: qsTr("Reset Layout to Defaults")
            Accessible.name: qsTr("Reset layout to defaults")
            onClicked: optionsDialog.layoutResetRequested()
        }
        Label {
            Layout.fillWidth: true
            text: qsTr("On startup")
            color: "#ffffff"
            font.pointSize: 10
        }
        ComboBox {
            Layout.fillWidth: true
            model: [qsTr("New Untitled Project"), qsTr("Load Previous Project")]
            currentIndex: optionsDialog.pendingStartupMode === "last" ? 1 : 0
            Accessible.name: qsTr("On startup")
            // activated (not currentIndexChanged): user choice only, so
            // staging updates from onOpened never write back.
            onActivated: optionsDialog.pendingStartupMode = index === 1 ? "last" : "new"
        }
        CheckBox {
            Layout.fillWidth: true
            text: qsTr("Clear recent projects on OK")
            checked: optionsDialog.pendingClearRecents
            Accessible.name: qsTr("Clear recent projects on OK")
            onToggled: optionsDialog.pendingClearRecents = checked
        }
    }
}
