import QtQuick

// "LABEL ........ VALUE". The value drops to its own line when the pair does not fit.
Item {
    id: root
    property string label: ""
    property string value: ""
    property color valueColor: TerminalTheme.phosphor
    // Above zero, values start at this offset and wrap instead of hugging the right edge.
    property int labelWidth: 0
    readonly property bool stacked: labelWidth > 0
        ? width < labelWidth * 3
        : nameText.implicitWidth + valueText.implicitWidth + 24 > width
    implicitHeight: stacked ? nameText.height + valueText.height
                            : Math.max(nameText.height, valueText.height)
    Accessible.role: Accessible.StaticText
    Accessible.name: label + " " + value

    TerminalText {
        id: nameText
        text: root.label
        font.pixelSize: TerminalTheme.smallTextSize
        color: TerminalTheme.muted
    }
    TerminalText {
        visible: !root.stacked
        x: nameText.width + 8
        width: Math.max(0, valueText.x - x - 8)
        text: ".".repeat(240)
        font.pixelSize: TerminalTheme.smallTextSize
        clip: true
        color: TerminalTheme.trace
        style: Text.Normal
    }
    TerminalText {
        id: valueText
        x: root.stacked ? 16 : root.labelWidth > 0 ? root.labelWidth : root.width - width
        y: root.stacked ? nameText.height : 0
        width: root.stacked || root.labelWidth > 0 ? root.width - x : implicitWidth
        text: root.value
        font.pixelSize: TerminalTheme.smallTextSize
        wrapMode: Text.Wrap
        color: root.valueColor
    }
}
