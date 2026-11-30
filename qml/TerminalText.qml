import QtQuick

Text {
    id: root
    // Fallback glyphs carry taller metrics than the terminal font. A fixed pitch and
    // a shared first baseline keep every line on one grid, whatever it contains.
    readonly property int gridBaseline: Math.round(font.pixelSize * TerminalTheme.baselineRatio)
    function alignBaseline(): void {
        // Only top-aligned text reports its ascent through baselineOffset.
        const shift = verticalAlignment !== Text.AlignTop ? 0
            : Math.max(0, gridBaseline - Math.round(baselineOffset - topPadding));
        if (shift !== topPadding) topPadding = shift;
    }
    color: TerminalTheme.phosphor
    font.family: TerminalTheme.fontFamily
    font.pixelSize: TerminalTheme.textSize
    textFormat: Text.PlainText
    renderType: Text.QtRendering
    style: Text.Outline
    styleColor: TerminalTheme.glow
    lineHeightMode: Text.FixedHeight
    lineHeight: Math.round(font.pixelSize * TerminalTheme.lineSpacing)
    bottomPadding: -topPadding
    onBaselineOffsetChanged: alignBaseline()
    onGridBaselineChanged: alignBaseline()
    onVerticalAlignmentChanged: alignBaseline()
    Component.onCompleted: alignBaseline()
}
