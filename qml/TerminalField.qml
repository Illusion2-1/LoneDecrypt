import QtQuick
import QtQuick.Controls.Basic

TextField {
    id: control
    implicitHeight: 50
    padding: 12
    color: TerminalTheme.bright
    placeholderTextColor: TerminalTheme.muted
    selectionColor: TerminalTheme.phosphor
    selectedTextColor: TerminalTheme.glass
    font.family: TerminalTheme.fontFamily
    font.pixelSize: 16
    selectByMouse: true
    background: Rectangle {
        color: "#0b190e"
        border.color: control.activeFocus ? TerminalTheme.phosphor : TerminalTheme.trace
    }
}
