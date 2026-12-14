pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import TlogViewer

ApplicationWindow {
    id: window
    width: 1024
    height: 680
    minimumWidth: 640
    minimumHeight: 440
    visible: true
    title: qsTr("TlogViewer")
    color: "#d6d9df"

    PlaybackController {
        id: playback
    }

    FileScreen {
        anchors.fill: parent
        visible: !playback.loaded
        controller: playback
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0
        visible: playback.loaded

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 42
            color: "#c5cbd4"
            border.color: "#1e293b"
            border.width: 1

            TabBar {
                id: tabBar
                anchors.left: parent.left
                anchors.leftMargin: 8
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 1
                spacing: 4
                background: Item {}

                Repeater {
                    model: [qsTr("Harita"), qsTr("Ham Veri")]

                    TabButton {
                        id: tabBtn
                        required property int index
                        required property string modelData

                        implicitWidth: 130
                        implicitHeight: 34
                        text: modelData

                        contentItem: Text {
                            text: tabBtn.text
                            font.pixelSize: 14
                            font.weight: tabBtn.checked ? Font.Bold : Font.Normal
                            color: tabBtn.checked ? "#0f172a" : "#64748b"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }

                        background: Rectangle {
                            color: tabBtn.checked ? "#d6d9df" : "#cfd4dc"
                            border.color: tabBtn.checked ? "#1e293b" : "#94a3b8"
                            border.width: tabBtn.checked ? 2 : 1
                            radius: 2
                        }
                    }
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabBar.currentIndex

            MapView {
                controller: playback
            }

            RawDataView {
                controller: playback
            }
        }

        TimelineBar {
            Layout.fillWidth: true
            controller: playback
        }
    }
}
