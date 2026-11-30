import QtQuick

TerminalRow {
    id: control
    property int textSize: TerminalTheme.smallTextSize
    // Optional right-hand state, joined to the label by a dot leader.
    property string value: ""
    Accessible.name: value ? text + " " + value : text
    contentItem: Item {
        implicitWidth: label.implicitWidth + (control.value ? stateText.implicitWidth + 32 : 0)
        implicitHeight: label.implicitHeight
        opacity: control.enabled ? 1 : 0.35

        TerminalText {
            id: label
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - (control.value ? stateText.width + 16 : 0)
            text: control.text
            font.pixelSize: control.textSize
            wrapMode: Text.Wrap
            color: control.ink
            style: control.selected ? Text.Normal : Text.Outline
        }
        TerminalText {
            visible: control.value.length > 0
            x: label.contentWidth + 8
            y: label.y
            width: Math.max(0, stateText.x - x - 8)
            text: ".".repeat(240)
            font.pixelSize: control.textSize
            clip: true
            color: control.selected ? TerminalTheme.glass : TerminalTheme.trace
            style: Text.Normal
        }
        TerminalText {
            id: stateText
            visible: control.value.length > 0
            anchors.right: parent.right
            y: label.y
            text: control.value
            font.pixelSize: control.textSize
            color: control.selected ? TerminalTheme.glass : TerminalTheme.bright
            style: control.selected ? Text.Normal : Text.Outline
        }
    }
}
