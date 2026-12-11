import QtQuick
import QtQuick.Dialogs

// "Save Project" file dialog. Pure UI: emits saveRequested(path) on accept;
// Main.qml owns the save business logic (project path, recents, pending intents).
FileDialog {
    id: saveProjectDialog
    objectName: "saveProjectDialog"
    title: qsTr("Save Project")
    fileMode: FileDialog.SaveFile
    defaultSuffix: "reels.json"
    nameFilters: [qsTr("PrimoReels projects (*.reels.json)"), qsTr("All files (*)")]

    // Emitted when the user confirms a save destination. Carries the selected path.
    signal saveRequested(string path)

    onAccepted: saveRequested(selectedFile.toString())
}
