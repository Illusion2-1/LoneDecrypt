pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: root
    required property var prediction
    required property UiText ui
    property string heading: ui.t("current")
    signal copyRequested(string text)
    readonly property bool available: prediction.status === "predicted"
    spacing: 10
    readonly property bool stackedLabels: width < 420 || width >= 700

    TerminalText {
        visible: root.heading.length > 0
        width: parent.width
        text: root.heading
        color: TerminalTheme.bright
        font.pixelSize: 17
        wrapMode: Text.Wrap
    }
    TerminalText {
        width: parent.width
        text: root.available ? root.ui.t("predicted") : root.ui.t("unavailable")
        font.pixelSize: 14
        color: TerminalTheme.muted
    }

    Grid {
        id: codeGrid
        width: parent.width
        columns: width >= 700 ? 3 : 1
        spacing: columns === 3 ? 24 : 0

        Repeater {
            model: ["ALPHA", "BRAVO", "CHARLIE"]
            delegate: Item {
                id: codeRow
                required property string modelData
                required property int index
                width: (codeGrid.width - codeGrid.spacing * (codeGrid.columns - 1)) / codeGrid.columns
                height: root.stackedLabels ? 78 : 54
                readonly property string code: root.available ? root.prediction.codes[index] : "--------"

                TerminalText {
                    id: label
                    y: 5
                    text: "0" + (codeRow.index + 1) + " / " + codeRow.modelData
                    color: TerminalTheme.muted
                    font.pixelSize: 14
                }
                TerminalText {
                    x: root.stackedLabels ? 0 : 160
                    y: root.stackedLabels ? 27 : 0
                    text: codeRow.code
                    Accessible.role: Accessible.StaticText
                    Accessible.name: codeRow.modelData + " " + codeRow.code
                    font.pixelSize: root.stackedLabels ? 28 : 32
                    font.letterSpacing: 2
                    lineHeight: 1
                    color: TerminalTheme.bright
                }
                TerminalButton {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.ui.t("copy")
                    Accessible.name: root.ui.t("copy") + " " + codeRow.modelData
                    enabled: root.available
                    framed: false
                    centered: true
                    onClicked: root.copyRequested(codeRow.code)
                }
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: 1
                    color: TerminalTheme.trace
                }
            }
        }
    }

    TerminalText {
        width: parent.width
        text: root.available ? root.ui.t("disclaimer") : root.ui.t(root.prediction.status || "noEvidence")
        font.pixelSize: 14
        wrapMode: Text.Wrap
        color: TerminalTheme.muted
    }
    TerminalText {
        width: parent.width
        visible: !!root.prediction.utc
        text: root.prediction.utc || ""
        font.pixelSize: 14
        color: TerminalTheme.muted
        wrapMode: Text.Wrap
    }
}
