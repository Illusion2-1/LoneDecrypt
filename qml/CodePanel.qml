pragma ComponentBehavior: Bound
import QtQuick

Column {
    id: root
    required property var prediction
    required property UiText ui
    property string heading: ui.t("current")
    signal copyRequested(string label, string text)
    readonly property bool available: prediction.status === "predicted"
    readonly property var confidence: prediction.confidence
    readonly property var hitRate: confidence?.historicalHitRate
    readonly property var silos: ["ALPHA", "BRAVO", "CHARLIE"]
    readonly property string codeKey: (prediction.codes || []).join()
    readonly property bool narrow: width < 340
    // Codes on the left, readouts beside them, once both fit on one screen row.
    readonly property bool wide: available && width >= 760
    readonly property real codeWidth: wide ? Math.min(470, width * 0.5) : width
    readonly property int codeRowHeight: Math.max(TerminalTheme.rowHeight, narrow ? 44 : 50)
    readonly property bool printsChildren: true
    // 0..1 while the digits are still being resolved; purely cosmetic.
    property real decryptProgress: 1
    property int roll: 0
    spacing: 6

    function decrypt(duration: int): void {
        if (!available) return;
        decryptAnimation.duration = duration;
        decryptAnimation.restart();
    }
    function settle(): void {
        decryptAnimation.stop();
        decryptProgress = 1;
    }
    function rolling(code: string, from: int, tick: int): string {
        let digits = "";
        for (let i = from; i < code.length; ++i)
            digits += (Number(code[i]) + (tick + 1) * (i * 2 + 3)) % 10;
        return digits;
    }
    function grouped(digits: string, offset: int): string {
        // Two groups of four, as read aloud at the keypad.
        return offset <= 4 && offset + digits.length > 4
            ? digits.slice(0, 4 - offset) + " " + digits.slice(4 - offset) : digits;
    }
    // A weekly rollover while the screen is open resolves the new digits in place.
    onCodeKeyChanged: if (visible) decrypt(TerminalTheme.queryDecryptDuration)

    NumberAnimation {
        id: decryptAnimation
        target: root
        property: "decryptProgress"
        from: 0
        to: 1
    }
    Timer {
        interval: 45
        repeat: true
        running: decryptAnimation.running
        onTriggered: root.roll += 1
    }

    Item {
        readonly property bool printsChildren: true
        width: parent.width
        height: root.wide ? Math.max(codes.height, readouts.y + readouts.height)
                          : readouts.y + readouts.height

        Column {
            id: codes
            readonly property bool printsChildren: true
            width: root.codeWidth

            Item {
                id: titleRow
                width: parent.width
                height: Math.max(title.height, copyAll.height)
                TerminalText {
                    id: title
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - (copyAll.visible ? copyAll.width + 16 : 0)
                    text: root.heading
                    color: TerminalTheme.bright
                    wrapMode: Text.Wrap
                }
                TerminalButton {
                    id: copyAll
                    visible: root.available
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    text: "[" + root.ui.t("copyAll") + "]"
                    onClicked: root.copyRequested(root.ui.t("allCodes"), root.silos.map(
                        (silo, index) => silo + " " + root.prediction.codes[index]).join("\n"))
                }
            }

            Repeater {
                model: root.available ? root.silos : []
                delegate: TerminalRow {
                    id: codeRow
                    required property string modelData
                    required property int index
                    readonly property string code: root.prediction.codes?.[index] || ""
                    // Silos resolve left to right, each one a beat behind the previous.
                    readonly property int locked: Math.floor(Math.max(0, Math.min(
                        1, root.decryptProgress * 1.5 - index * 0.25)) * code.length)
                    width: codes.width
                    topPadding: 2
                    bottomPadding: 2
                    implicitHeight: root.codeRowHeight
                    Accessible.name: modelData + " " + code
                    Accessible.description: root.ui.t("copy")
                    onClicked: root.copyRequested(modelData, code)
                    contentItem: Item {
                        TerminalText {
                            anchors.verticalCenter: parent.verticalCenter
                            text: codeRow.modelData
                            font.pixelSize: root.narrow ? 13 : TerminalTheme.smallTextSize
                            color: codeRow.selected ? TerminalTheme.glass : TerminalTheme.muted
                            style: codeRow.selected ? Text.Normal : Text.Outline
                        }
                        Row {
                            x: root.narrow ? 66 : 110
                            anchors.verticalCenter: parent.verticalCenter
                            TerminalText {
                                text: root.grouped(codeRow.code.slice(0, codeRow.locked), 0)
                                font.pixelSize: root.narrow ? 24 : 30
                                font.letterSpacing: 1
                                color: codeRow.selected ? TerminalTheme.glass : TerminalTheme.bright
                                style: codeRow.selected ? Text.Normal : Text.Outline
                            }
                            TerminalText {
                                visible: codeRow.locked < codeRow.code.length
                                text: root.grouped(root.rolling(codeRow.code, codeRow.locked, root.roll),
                                                   codeRow.locked)
                                font.pixelSize: root.narrow ? 24 : 30
                                font.letterSpacing: 1
                                color: codeRow.selected ? TerminalTheme.glass : TerminalTheme.muted
                                style: Text.Normal
                            }
                        }
                        TerminalText {
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            text: "[" + root.ui.t("copy") + "]"
                            font.pixelSize: TerminalTheme.smallTextSize
                            color: codeRow.ink
                            style: codeRow.selected ? Text.Normal : Text.Outline
                        }
                    }
                }
            }

            Rectangle {
                visible: !root.available && !!root.prediction.status
                width: parent.width
                height: message.height + 20
                color: "#1e1c10"
                Rectangle {
                    width: 3
                    height: parent.height
                    color: TerminalTheme.caution
                }
                Column {
                    id: message
                    x: 14
                    y: 10
                    width: parent.width - 28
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
                        font.pixelSize: TerminalTheme.smallTextSize
                        wrapMode: Text.Wrap
                        Accessible.role: Accessible.StaticText
                        Accessible.name: text
                    }
                }
            }
        }

        Column {
            id: readouts
            // Beside the codes, two readouts share one code row so both print together.
            readonly property bool printsChildren: !root.wide
            readonly property real pitch: root.wide ? root.codeRowHeight / 2 : 0
            x: root.wide ? root.codeWidth + 48 : 0
            y: root.wide ? titleRow.height : codes.height + 8
            width: root.width - x
            spacing: root.wide ? 0 : 2

            TerminalReadout {
                visible: !!root.confidence
                width: parent.width
                height: Math.max(implicitHeight, readouts.pitch)
                label: root.ui.t("confidence")
                value: root.confidence ? root.ui.t(root.confidence.tier) : ""
                valueColor: root.confidence?.tier === "low" ? TerminalTheme.caution
                                                            : TerminalTheme.bright
            }
            TerminalReadout {
                visible: !!root.confidence
                width: parent.width
                height: Math.max(implicitHeight, readouts.pitch)
                label: root.ui.t("hitRate")
                value: root.hitRate ? root.ui.t("hitRateValue").arg(root.hitRate.percent.toFixed(1))
                                                                 .arg(root.hitRate.isoYear)
                                                                 .arg(root.hitRate.weeks)
                                    : root.ui.t("noHitRate")
            }
            TerminalReadout {
                visible: !!root.confidence
                width: parent.width
                height: Math.max(implicitHeight, readouts.pitch)
                label: root.ui.t("cycle")
                value: root.confidence
                       ? "T+" + Math.floor(root.confidence.hoursSinceStart) + "H / 168H" : ""
            }
            TerminalReadout {
                visible: !!root.prediction.utc
                width: parent.width
                height: Math.max(implicitHeight, readouts.pitch)
                label: root.ui.t("instant")
                value: (root.prediction.utc || "").slice(0, 16) + " UTC"
            }
        }
    }

    TerminalText {
        visible: root.available
        width: parent.width
        text: root.ui.t("disclaimer")
        font.pixelSize: TerminalTheme.smallTextSize
        color: TerminalTheme.muted
        wrapMode: Text.Wrap
    }
}
