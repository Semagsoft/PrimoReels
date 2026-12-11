import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Export Sequence dialog. Configures export presets, then prompts for a
// destination file. Pure UI: emits exportRequested(path, settings) when the
// user completes the flow. Main.qml owns calling timelineEngine.exportSequence.
Dialog {
    id: exportDialog
    objectName: "exportDialog"
    title: qsTr("Export Sequence")
    modal: true
    standardButtons: Dialog.Ok | Dialog.Cancel

    // Emitted when the user completes the export flow.
    // Main.qml reads exportDialog.exportSettings for the settings map.
    signal exportRequested(string path)

    // Working settings, built up by the UI controls.
    property var exportSettings

    Component.onCompleted: {
        exportSettings = {
            container: "mp4",
            videoCodec: "libx264",
            audioCodec: "aac",
            fps: 30,
            videoBitRate: 0,
            audioBitRate: 128000
        };
    }

    onAccepted: exportFileDialog.open()

    ColumnLayout {
        spacing: 10
        Layout.fillWidth: true

        Label {
            text: qsTr("Export preset")
            color: "#cccccc"
            font.pointSize: 9
            Layout.fillWidth: true
        }

        ComboBox {
            Layout.fillWidth: true
            model: [
                qsTr("H.264 MP4 (default)"),
                qsTr("MPEG-4 MP4"),
                qsTr("H.264 MP4 (high bitrate)"),
                qsTr("MPEG-4 MP4 (low bitrate)")
            ]
            currentIndex: 0
            Accessible.name: qsTr("Export preset")
            onActivated: {
                switch (index) {
                    case 0:
                        exportDialog.exportSettings = {
                            container: "mp4", videoCodec: "libx264",
                            audioCodec: "aac", fps: 30,
                            videoBitRate: 0, audioBitRate: 128000
                        };
                        break;
                    case 1:
                        exportDialog.exportSettings = {
                            container: "mp4", videoCodec: "mpeg4",
                            audioCodec: "aac", fps: 30,
                            videoBitRate: 0, audioBitRate: 128000
                        };
                        break;
                    case 2:
                        exportDialog.exportSettings = {
                            container: "mp4", videoCodec: "libx264",
                            audioCodec: "aac", fps: 30,
                            videoBitRate: 10000000, audioBitRate: 192000
                        };
                        break;
                    case 3:
                        exportDialog.exportSettings = {
                            container: "mp4", videoCodec: "mpeg4",
                            audioCodec: "aac", fps: 30,
                            videoBitRate: 1000000, audioBitRate: 64000
                        };
                        break;
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Container")
                color: "#cccccc"
                font.pointSize: 9
                Layout.preferredWidth: 100
                Accessible.name: qsTr("Export container")
            }
            ComboBox {
                Layout.fillWidth: true
                model: [qsTr("MP4"), qsTr("MKV"), qsTr("MOV"), qsTr("WebM"), qsTr("AVI")]
                currentIndex: 0
                Accessible.name: qsTr("Export container")
                onActivated: {
                    exportDialog.exportSettings.container =
                        index === 0 ? "mp4" : index === 1 ? "mkv" :
                        index === 2 ? "mov" : index === 3 ? "webm" : "avi";
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Video codec")
                color: "#cccccc"
                font.pointSize: 9
                Layout.preferredWidth: 100
                Accessible.name: qsTr("Export video codec")
            }
            ComboBox {
                Layout.fillWidth: true
                model: [qsTr("H.264"), qsTr("H.265 / HEVC"), qsTr("MPEG-4")]
                currentIndex: 0
                Accessible.name: qsTr("Export video codec")
                onActivated: {
                    exportDialog.exportSettings.videoCodec =
                        index === 0 ? "libx264" : index === 1 ? "libx265" : "mpeg4";
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Frame rate (fps)")
                color: "#cccccc"
                font.pointSize: 9
                Layout.preferredWidth: 100
                Accessible.name: qsTr("Export frame rate")
            }
            SpinBox {
                Layout.fillWidth: true
                from: 1
                to: 120
                value: exportDialog.exportSettings.fps
                Accessible.name: qsTr("Export frame rate")
                onValueModified: exportDialog.exportSettings.fps = value
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Rate control mode")
                color: "#cccccc"
                font.pointSize: 9
                Layout.preferredWidth: 100
                Accessible.name: qsTr("Export rate control mode")
            }
            ComboBox {
                Layout.fillWidth: true
                model: [qsTr("Quality (CRF)"), qsTr("Bitrate (CBR)")]
                currentIndex: 0
                Accessible.name: qsTr("Export rate control mode")
                onActivated: {
                    exportDialog.exportSettings.rateControlMode =
                        index === 0 ? "crf" : "cbr";
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Two-pass encoding")
                color: "#cccccc"
                font.pointSize: 9
                Layout.preferredWidth: 100
                Accessible.name: qsTr("Export two-pass encoding")
                Accessible.description: qsTr("Two-pass encoding analyzes the timeline first, then re-encodes with optimal bitrate allocation. Doubles encode time.")
            }
            CheckBox {
                Layout.fillWidth: true
                Accessible.name: qsTr("Export two-pass encoding")
                Accessible.description: qsTr("Two-pass encoding analyzes the timeline first, then re-encodes with optimal bitrate allocation. Doubles encode time.")
                checked: exportDialog.exportSettings.twoPass === true
                onToggled: exportDialog.exportSettings.twoPass = checked
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Hardware acceleration")
                color: "#cccccc"
                font.pointSize: 9
                Layout.preferredWidth: 100
                Accessible.name: qsTr("Export hardware acceleration")
                Accessible.description: qsTr("Use GPU hardware encoders (NVENC, VAAPI, QSV, AMF) for faster export. Falls back to software encoding if unavailable.")
            }
            ComboBox {
                Layout.fillWidth: true
                model: [qsTr("None"), qsTr("Auto"), qsTr("NVENC"), qsTr("VAAPI"), qsTr("QSV"), qsTr("AMF")]
                currentIndex: 0
                Accessible.name: qsTr("Export hardware acceleration")
                Accessible.description: qsTr("Use GPU hardware encoders (NVENC, VAAPI, QSV, AMF) for faster export. Falls back to software encoding if unavailable.")
                onActivated: {
                    exportDialog.exportSettings.hwAccel =
                        index === 0 ? "none" : index === 1 ? "auto" :
                        index === 2 ? "nvenc" : index === 3 ? "vaapi" :
                        index === 4 ? "qsv" : "amf";
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Video bitrate (kbps, 0 = default)")
                color: "#cccccc"
                font.pointSize: 9
                Layout.preferredWidth: 100
                Accessible.name: qsTr("Export video bitrate")
            }
            SpinBox {
                Layout.fillWidth: true
                from: 0
                to: 50000
                value: exportDialog.exportSettings.videoBitRate / 1000
                Accessible.name: qsTr("Export video bitrate")
                onValueModified:
                    exportDialog.exportSettings.videoBitRate = value * 1000
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Label {
                text: qsTr("Audio codec")
                color: "#cccccc"
                font.pointSize: 9
                Layout.preferredWidth: 100
                Accessible.name: qsTr("Export audio codec")
            }
            ComboBox {
                Layout.fillWidth: true
                model: [qsTr("AAC"), qsTr("MP3"), qsTr("Opus"), qsTr("FLAC"), qsTr("None")]
                currentIndex: 0
                Accessible.name: qsTr("Export audio codec")
                onActivated: {
                    exportDialog.exportSettings.audioCodec =
                        index === 0 ? "aac" : index === 1 ? "mp3" :
                        index === 2 ? "opus" : index === 3 ? "flac" : "";
                }
            }
        }
    }

    FileDialog {
        id: exportFileDialog
        objectName: "exportFileDialog"
        title: qsTr("Choose Export Destination")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "mp4"
        nameFilters: [qsTr("MP4 video (*.mp4)"), qsTr("All files (*)")]

        onAccepted: {
            exportDialog.exportRequested(selectedFile.toString());
        }
    }
}
