import QtQuick
import QtQuick.Controls.Basic

Button {
    id: control
    property bool framed: true
    property bool centered: false
    padding: 12
    implicitHeight: Math.max(48, implicitContentHeight + topPadding + bottomPadding)
    implicitWidth: Math.max(48, implicitContentWidth + leftPadding + rightPadding)
    Accessible.name: text
    contentItem: TerminalText {
        text: control.text
        font.pixelSize: 14
        wrapMode: Text.Wrap
        horizontalAlignment: control.centered ? Text.AlignHCenter : Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        color: control.down || control.highlighted ? TerminalTheme.glass
               : control.hovered || control.visualFocus ? TerminalTheme.bright : TerminalTheme.phosphor
        opacity: control.enabled ? 1 : 0.35
        style: Text.Normal
    }
    background: Rectangle {
        color: control.down || control.highlighted ? TerminalTheme.phosphor
               : control.hovered || control.visualFocus ? "#18301b" : "transparent"
        border.width: 1
        border.color: control.visualFocus ? TerminalTheme.bright
                     : control.framed ? TerminalTheme.trace : "transparent"
        opacity: control.enabled ? 1 : 0.35
    }
}
