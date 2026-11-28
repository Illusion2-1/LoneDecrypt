import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 1100
    height: 720
    minimumWidth: Qt.platform.os === "android" ? 0 : 640
    minimumHeight: Qt.platform.os === "android" ? 0 : 400
    visible: true
    title: Qt.application.name
    color: "#101214"
}
