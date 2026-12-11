import QtQuick
import QtQuick.Dialogs

// "Open Project" file dialog. Pure UI: emits openRequested(path) on accept.
// Main.qml owns the load business logic (unsaved-changes guard, recents).
FileDialog {
    id: openProjectDialog
    objectName: "openProjectDialog"
    title: qsTr("Open Project")
    fileMode: FileDialog.OpenFile
    nameFilters: [qsTr("PrimoReels projects (*.reels.json)"), qsTr("All files (*)")]

    // Emitted when the user confirms an open. Carries the selected path.
    signal openRequested(string path)

    onAccepted: openRequested(selectedFile.toString())
}
