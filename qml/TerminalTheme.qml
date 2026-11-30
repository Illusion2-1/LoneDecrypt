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
    readonly property real lineSpacing: 1.45
    readonly property int cursorInterval: 530
    readonly property int warmupDuration: 480
    readonly property int drainDuration: 1050

    readonly property FontLoader terminalFont: FontLoader {
        source: "qrc:/fonts/LiberationMono-Regular.ttf"
    }
}
