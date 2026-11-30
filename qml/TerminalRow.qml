import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Templates as T

// A selectable terminal line. The pointer or keyboard cursor inverts the whole row.
Button {
    id: control
    readonly property bool cursorOnRow: (Window.activeFocusItem as T.AbstractButton) !== null
    // Only one row is inverted at a time: the keyboard cursor outranks a resting pointer.
    readonly property bool selected: enabled && (down || visualFocus
                                                 || (hovered && (activeFocus || !cursorOnRow)))
    readonly property color ink: selected ? TerminalTheme.glass
                               : highlighted ? TerminalTheme.bright : TerminalTheme.phosphor
    padding: 0
    horizontalPadding: 0
    topPadding: 6
    bottomPadding: 6
    leftInset: -TerminalTheme.rowBleed
    rightInset: -TerminalTheme.rowBleed
    implicitHeight: Math.max(TerminalTheme.rowHeight, implicitContentHeight + topPadding + bottomPadding)
    implicitWidth: Math.max(48, implicitContentWidth + leftPadding + rightPadding)
    // The cursor follows the pointer only when it moves, not when a row appears under it.
    HoverHandler {
        property point seen
        property bool tracked: false
        enabled: control.hoverEnabled
        onHoveredChanged: if (!hovered) tracked = false
        onPointChanged: {
            const at = point.scenePosition;
            const moved = hovered && tracked && (at.x !== seen.x || at.y !== seen.y);
            seen = at;
            tracked = hovered;
            if (moved && control.cursorOnRow && !control.activeFocus)
                control.forceActiveFocus(Qt.MouseFocusReason);
        }
    }
    // A held key must not carry on into whatever row the next page focuses.
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) click(); }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) click(); }
    background: Rectangle {
        color: !control.selected ? "transparent"
               : control.down ? TerminalTheme.bright : TerminalTheme.phosphor
    }
}
