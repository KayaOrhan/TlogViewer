import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs
import QtQuick.Layouts
import TlogViewer

Rectangle {
    id: root
    required property PlaybackController controller

    color: "#d6d9df"

    FileDialog {
        id: fileDialog
        title: qsTr("TLOG Dosyası Seç")
        nameFilters: [qsTr("TLOG Dosyaları (*.tlog)"), qsTr("Tüm Dosyalar (*)")]
        onAccepted: root.controller.LoadFile(selectedFile)
    }

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 20

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("TLOG PARSER")
            font.pixelSize: 36
            font.weight: Font.DemiBold
            color: "#1e293b"
        }

        Button {
            id: loadButton
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 260
            implicitHeight: 44
            enabled: !root.controller.loading
            text: root.controller.loading
                  ? qsTr("Yükleniyor...")
                  : qsTr("TLOG Dosyası Yükle")

            contentItem: Text {
                text: loadButton.text
                font.pixelSize: 15
                font.weight: Font.Medium
                color: loadButton.enabled ? "#1e293b" : "#64748b"
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            background: Rectangle {
                color: loadButton.down ? "#bfc5ce" : (loadButton.hovered ? "#eef1f5" : "#e2e6ec")
                border.color: "#1e293b"
                border.width: 2
                radius: 2
            }

            onClicked: fileDialog.open()
        }

        BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            running: root.controller.loading
            visible: root.controller.loading
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            Layout.maximumWidth: 480
            visible: root.controller.errorMessage.length > 0
            text: root.controller.errorMessage
            color: "#b91c1c"
            font.pixelSize: 13
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
        }
    }
}
