pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

// A prompt line: "> input" over a rule, with an underline cursor that keeps digits legible.
TextField {
    id: control
    implicitHeight: TerminalTheme.rowHeight + 6
    padding: 0
    leftPadding: prompt.width + 10
    verticalAlignment: TextInput.AlignVCenter
    color: TerminalTheme.bright
    placeholderTextColor: TerminalTheme.muted
    selectionColor: TerminalTheme.phosphor
    selectedTextColor: TerminalTheme.glass
    font.family: TerminalTheme.fontFamily
    font.pixelSize: 18
    selectByMouse: true
    background: Item {
        TerminalText {
            id: prompt
            anchors.verticalCenter: parent.verticalCenter
            text: ">"
            font.pixelSize: control.font.pixelSize
            color: control.activeFocus ? TerminalTheme.bright : TerminalTheme.muted
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: control.activeFocus ? TerminalTheme.phosphor : TerminalTheme.trace
        }
    }
    cursorDelegate: Item {
        id: caret
        property bool on: true
        width: Math.round(control.font.pixelSize * 0.6)
        visible: control.cursorVisible && on
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 3
            color: TerminalTheme.bright
        }
        Timer {
            interval: TerminalTheme.cursorInterval
            repeat: true
            running: control.cursorVisible
            onRunningChanged: caret.on = true
            onTriggered: caret.on = !caret.on
        }
        Connections {
            target: control
            function onCursorPositionChanged() { caret.on = true; }
        }
    }
}
