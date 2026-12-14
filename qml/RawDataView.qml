pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import TlogViewer

Rectangle {
    id: root
    required property PlaybackController controller

    color: "#d6d9df"

    function centerActiveRow() {
        if (root.visible && listView.height > 0 && listView.count > 0 && root.controller.currentIndex >= 0) {
            listView.positionViewAtIndex(root.controller.currentIndex, ListView.Center)
        }
    }

    onVisibleChanged: {
        if (visible) {
            Qt.callLater(root.centerActiveRow)
        }
    }

    Connections {
        target: root.controller
        function onCurrentPacketChanged() {
            root.centerActiveRow()
        }
    }

    ListView {
        id: listView
        anchors.fill: parent
        anchors.margins: 12
        clip: true
        spacing: 4
        model: root.controller.packetModel
        currentIndex: root.controller.currentIndex
        highlightFollowsCurrentItem: false
        boundsBehavior: Flickable.StopAtBounds
        onHeightChanged: {
            if (root.visible) {
                Qt.callLater(root.centerActiveRow)
            }
        }

        ScrollBar.vertical: ScrollBar {
            policy: ScrollBar.AsNeeded
        }

        delegate: Rectangle {
            id: rowBox
            required property int index
            required property string timestampText
            required property string messageName
            required property string payloadText

            readonly property bool isActive: index === root.controller.currentIndex

            width: listView.width - 14
            height: 34
            radius: 2
            color: isActive ? "#dbeafe" : "#eef0f4"
            border.color: isActive ? "#1d4ed8" : "#94a3b8"
            border.width: isActive ? 2 : 1

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 10

                Label {
                    Layout.preferredWidth: 54
                    text: rowBox.timestampText
                    font.family: "Consolas"
                    font.pixelSize: 13
                    font.weight: rowBox.isActive ? Font.Bold : Font.Normal
                    color: "#0f172a"
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    Layout.topMargin: 6
                    Layout.bottomMargin: 6
                    color: rowBox.isActive ? "#1d4ed8" : "#94a3b8"
                }

                Label {
                    Layout.preferredWidth: 210
                    text: rowBox.messageName
                    font.family: "Consolas"
                    font.pixelSize: 13
                    font.weight: rowBox.isActive ? Font.Bold : Font.Normal
                    color: "#0f172a"
                    elide: Text.ElideRight
                }

                Rectangle {
                    Layout.preferredWidth: 1
                    Layout.fillHeight: true
                    Layout.topMargin: 6
                    Layout.bottomMargin: 6
                    color: rowBox.isActive ? "#1d4ed8" : "#94a3b8"
                }

                Label {
                    Layout.fillWidth: true
                    text: rowBox.payloadText
                    font.family: "Consolas"
                    font.pixelSize: 13
                    color: "#1e293b"
                    elide: Text.ElideRight
                }
            }

            MouseArea {
                anchors.fill: parent
                onClicked: root.controller.SeekToIndex(rowBox.index)
            }
        }
    }
}
