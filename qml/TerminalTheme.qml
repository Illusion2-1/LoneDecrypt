pragma Singleton
import QtQuick

QtObject {
    readonly property color housing: "#10150f"
    readonly property color glass: "#071009"
    readonly property color phosphor: "#a8db87"
    readonly property color bright: "#c5eea6"
    readonly property color caution: "#e4c37e"
    readonly property color muted: "#70965e"
    readonly property color trace: "#283e25"
    readonly property color glow: "#267da64d"
    readonly property string fontFamily: terminalFont.name
    readonly property int textSize: 17
    readonly property int compactTextSize: 14
    readonly property int smallTextSize: 14
    readonly property real lineSpacing: 1.64
    readonly property real baselineRatio: 1.16
    readonly property bool touch: Qt.platform.os === "android" || Qt.platform.os === "ios"
    readonly property int rowHeight: touch ? 48 : 36
    // Selection bars extend past the text so labels stay aligned with body copy.
    readonly property int rowBleed: 8
    readonly property int cursorInterval: 530
    readonly property int warmupDuration: 480
    readonly property int drainDuration: 620
    readonly property int typeInterval: 4
    readonly property int introLineInterval: 55
    readonly property int pageLineInterval: 24
    readonly property int decryptDuration: 1200
    readonly property int queryDecryptDuration: 450

    readonly property FontLoader terminalFont: FontLoader {
        source: "qrc:/fonts/LiberationMono-Regular.ttf"
    }
}
