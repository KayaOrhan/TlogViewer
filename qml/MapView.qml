pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls.Basic
import QtLocation
import QtPositioning
import TlogViewer

Item {
    id: root
    required property PlaybackController controller

    function selectCustomMapType() {
        for (let i = 0; i < map.supportedMapTypes.length; ++i) {
            if (map.supportedMapTypes[i].style === MapType.CustomMap) {
                map.activeMapType = map.supportedMapTypes[i]
                break
            }
        }
    }

    function resetViewport() {
        if (root.controller.loaded && root.controller.routeCenter.isValid) {
            map.center = root.controller.routeCenter
            map.zoomLevel = root.controller.initialZoomLevel
        }
    }

    Connections {
        target: root.controller
        function onLoadedChanged() {
            root.resetViewport()
        }
    }

    Plugin {
        id: osmPlugin
        name: "osm"

        PluginParameter {
            name: "osm.mapping.providersrepository.disabled"
            value: "true"
        }
        PluginParameter {
            name: "osm.mapping.custom.host"
            value: "https://tile.openstreetmap.org/"
        }
        PluginParameter {
            name: "osm.useragent"
            value: "TlogViewer/0.1"
        }
    }

    Map {
        id: map
        anchors.fill: parent
        plugin: osmPlugin
        zoomLevel: 15

        Component.onCompleted: {
            root.selectCustomMapType()
            root.resetViewport()
        }

        onSupportedMapTypesChanged: root.selectCustomMapType()

        MapPolyline {
            line.width: 3
            line.color: "#2563eb"
            path: root.controller.routePoints
        }

        MapQuickItem {
            visible: root.controller.hasPosition
            coordinate: root.controller.currentCoordinate
            anchorPoint.x: markerDot.width / 2
            anchorPoint.y: markerDot.height / 2

            sourceItem: Rectangle {
                id: markerDot
                width: 18
                height: 18
                radius: 9
                color: "#ef4444"
                border.color: "#ffffff"
                border.width: 3
            }
        }

        WheelHandler {
            acceptedDevices: Qt.platform.pluginName === "cocoa" || Qt.platform.pluginName === "wayland"
                             ? PointerDevice.Mouse | PointerDevice.TouchPad
                             : PointerDevice.Mouse
            rotationScale: 1 / 120
            property: "zoomLevel"
        }

        DragHandler {
            target: null
            onTranslationChanged: (delta) => map.pan(-delta.x, -delta.y)
        }
    }

    Rectangle {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 12
        width: coordLabel.implicitWidth + 20
        height: coordLabel.implicitHeight + 12
        radius: 4
        color: "#e6ffffff"
        border.color: "#1e293b"
        border.width: 1

        Label {
            id: coordLabel
            anchors.centerIn: parent
            font.family: "Consolas"
            font.pixelSize: 12
            color: "#0f172a"
            text: root.controller.hasPosition
                  ? qsTr("Lat: %1   Lon: %2")
                        .arg(root.controller.currentLat.toFixed(7))
                        .arg(root.controller.currentLon.toFixed(7))
                  : qsTr("GPS verisi bekleniyor...")
        }
    }
}
