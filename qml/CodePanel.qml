pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: root
    required property var prediction
    required property UiText ui
    property string heading: ui.t("current")
    signal copyRequested(string text)
    readonly property bool available: prediction.status === "predicted"
    readonly property var confidence: prediction.confidence
    readonly property var hitRate: confidence?.historicalHitRate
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
        visible: root.available
        width: parent.width
        text: root.confidence ? root.ui.t("confidence").arg(root.ui.t(root.confidence.tier))
                                + "  ·  " + root.ui.t("cycleAge").arg(Math.floor(root.confidence.hoursSinceStart))
                              : root.ui.t("predicted")
        font.pixelSize: 14
        color: TerminalTheme.phosphor
        wrapMode: Text.Wrap
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }

    Rectangle {
        visible: !root.available && !!root.prediction.status
        width: parent.width
        height: message.height + 24
        color: "#1e1c10"
        Rectangle {
            width: 3
            height: parent.height
            color: TerminalTheme.caution
        }
        Column {
            id: message
            x: 14
            y: 12
            width: parent.width - 28
            spacing: 5
            TerminalText {
                width: parent.width
                text: root.ui.t("unavailable")
                color: TerminalTheme.caution
                wrapMode: Text.Wrap
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            TerminalText {
                width: parent.width
                text: root.ui.t(root.prediction.status || "")
                font.pixelSize: 14
                wrapMode: Text.Wrap
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
        }
    }

    Grid {
        id: codeGrid
        visible: root.available
        width: parent.width
        columns: width >= 700 ? 3 : 1
        spacing: columns === 3 ? 24 : 0

        Repeater {
            model: root.available ? ["ALPHA", "BRAVO", "CHARLIE"] : []
            delegate: Item {
                id: codeRow
                required property string modelData
                required property int index
                width: (codeGrid.width - codeGrid.spacing * (codeGrid.columns - 1)) / codeGrid.columns
                height: root.stackedLabels ? 78 : 54
                readonly property string code: root.prediction.codes?.[index] || ""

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
        visible: !!root.confidence
        width: parent.width
        text: root.hitRate ? root.ui.t("historicalHitRate").arg(root.hitRate.percent.toFixed(1))
                                                           .arg(root.hitRate.isoYear).arg(root.hitRate.weeks)
                           : root.ui.t("noHistoricalHitRate")
        font.pixelSize: 14
        color: TerminalTheme.phosphor
        wrapMode: Text.Wrap
        Accessible.role: Accessible.StaticText
        Accessible.name: text
    }
    TerminalText {
        width: parent.width
        visible: !!root.prediction.utc
        text: (root.prediction.utc || "") + (root.available ? "  ·  " + root.ui.t("disclaimer") : "")
        font.pixelSize: 14
        color: TerminalTheme.muted
        wrapMode: Text.Wrap
    }
}
