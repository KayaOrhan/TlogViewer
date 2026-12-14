import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import TlogViewer

Rectangle {
    id: root
    required property PlaybackController controller

    implicitHeight: 52
    color: "#cfd4dc"
    border.color: "#1e293b"
    border.width: 1

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        spacing: 12

        Label {
            text: root.controller.currentTimeText
            font.family: "Consolas"
            font.pixelSize: 14
            color: "#1e293b"
        }

        Slider {
            id: timelineSlider
            Layout.fillWidth: true
            from: 0.0
            to: Math.max(0.001, root.controller.durationSec)

            Binding {
                target: timelineSlider
                property: "value"
                value: root.controller.elapsedSec
                when: !timelineSlider.pressed
            }

            onMoved: root.controller.SeekToElapsedSec(value)
        }

        Label {
            text: root.controller.durationText
            font.family: "Consolas"
            font.pixelSize: 14
            color: "#1e293b"
        }
    }
}
