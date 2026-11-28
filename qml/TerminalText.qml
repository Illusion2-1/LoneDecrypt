import QtQuick

Text {
    color: TerminalTheme.phosphor
    font.family: TerminalTheme.fontFamily
    font.pixelSize: TerminalTheme.textSize
    textFormat: Text.PlainText
    renderType: Text.QtRendering
    style: Text.Outline
    styleColor: TerminalTheme.glow
    lineHeight: TerminalTheme.lineSpacing
}
