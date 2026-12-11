import QtQuick
import QtQuick.Dialogs

// "Unsaved Changes" confirmation dialog. Pure UI: emits saveRequested,
// discardRequested, or cancelled based on the user's choice. Main.qml owns
// the follow-through (quit/new/open intent).
MessageDialog {
    id: unsavedChangesDialog
    objectName: "unsavedChangesDialog"
    title: qsTr("Unsaved Changes")
    text: qsTr("The project has unsaved changes. Save before continuing?")
    buttons: MessageDialog.Save | MessageDialog.Discard | MessageDialog.Cancel

    // Emitted when the user chooses Save.
    signal saveRequested()
    // Emitted when the user chooses Discard.
    signal discardRequested()
    // Emitted when the user chooses Cancel.
    signal cancelled()

    onButtonClicked: function(button, role) {
        if (button === MessageDialog.Save) {
            saveRequested();
        } else if (button === MessageDialog.Discard) {
            discardRequested();
        } else {
            cancelled();
        }
    }
}
