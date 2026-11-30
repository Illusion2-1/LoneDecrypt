pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

FocusScope {
    id: root
    required property AppController controller
    required property UiText ui
    property string page: "menu"
    property var queryResult: ({})
    readonly property bool queryHasPrediction: ["predicted", "ambiguous", "noEvidence"].includes(queryResult.status)
    property string queryZone: "local"
    property string notice: ""
    signal replayRequested()

    function back(): bool {
        if (page === "menu") return false;
        page = "menu";
        return true;
    }
    function notify(key: string): void {
        notice = key;
        noticeTimer.restart();
    }
    function copy(text: string): void {
        controller.copyText(text);
        notify("copied");
    }
    function query(): void {
        InputMethod.hide();
        queryResult = controller.predictForText(dateInput.text, queryZone);
    }
    function editQuery(): void {
        queryResult = ({});
    }
    onPageChanged: {
        scroller.contentY = 0;
        notice = "";
        InputMethod.hide();
        if (page === "menu" || page === "current") controller.refreshCurrent();
    }
    Timer { id: noticeTimer; interval: 2400; onTriggered: root.notice = "" }
    Shortcut { sequence: "1"; enabled: root.visible && root.page === "menu"; onActivated: root.page = "query" }
    Shortcut { sequence: "2"; enabled: root.visible && root.page === "menu"; onActivated: root.page = "settings" }
    Shortcut { sequence: "3"; enabled: root.visible && root.page === "menu"; onActivated: root.page = "about" }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            TerminalButton {
                visible: root.page !== "menu"
                text: root.ui.t(root.page === "current" ? "menuBack" : "back")
                framed: false
                onClicked: root.back()
            }
            TerminalText {
                Layout.fillWidth: true
                text: root.page === "menu" ? "LONEDECRYPT" : root.ui.t(root.page)
                font.pixelSize: root.page === "menu" ? 25 : 16
                color: TerminalTheme.bright
                wrapMode: Text.Wrap
            }
            TerminalText {
                visible: root.width > 620
                text: "TERMLINK / 76"
                color: TerminalTheme.muted
                font.pixelSize: 14
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: TerminalTheme.phosphor; opacity: 0.6 }

        Flickable {
            id: scroller
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: width
            contentHeight: content.height + 12
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            flickableDirection: Flickable.VerticalFlick
            ScrollBar.vertical: ScrollBar {
                id: terminalScroll
                policy: ScrollBar.AsNeeded
                contentItem: Rectangle {
                    implicitWidth: 3
                    implicitHeight: 24
                    color: TerminalTheme.muted
                    opacity: terminalScroll.size < 1 ? (terminalScroll.active ? 0.9 : 0.3) : 0
                }
            }

            Column {
                id: content
                width: scroller.width - 8
                spacing: 18

                TerminalText {
                    visible: root.page === "menu"
                    width: parent.width
                    text: root.ui.t("subtitle")
                    color: TerminalTheme.muted
                    font.pixelSize: 14
                    wrapMode: Text.Wrap
                }

                CodePanel {
                    visible: root.page === "menu" || root.page === "current"
                    width: parent.width
                    ui: root.ui
                    heading: root.page === "current" ? "" : root.ui.t("current")
                    prediction: root.controller.currentPrediction
                    onCopyRequested: text => root.copy(text)
                }

                Column {
                    visible: root.page === "menu"
                    width: parent.width
                    spacing: 8
                    TerminalText {
                        text: root.ui.t("menuPrompt")
                        font.pixelSize: 14
                        color: TerminalTheme.muted
                    }
                    GridLayout {
                        width: parent.width
                        columns: width >= 700 ? 3 : 1
                        columnSpacing: 8
                        rowSpacing: 8
                        TerminalButton {
                            Layout.fillWidth: true
                            text: "[1]  " + root.ui.t("query")
                            onClicked: root.page = "query"
                        }
                        TerminalButton {
                            Layout.fillWidth: true
                            text: "[2]  " + root.ui.t("settings")
                            onClicked: root.page = "settings"
                        }
                        TerminalButton {
                            Layout.fillWidth: true
                            text: "[3]  " + root.ui.t("about")
                            onClicked: root.page = "about"
                        }
                    }
                }

                Column {
                    visible: root.page === "current"
                    width: parent.width
                    spacing: 12
                    TerminalText {
                        width: parent.width
                        text: root.ui.t("autoRefresh")
                        font.pixelSize: 14
                        color: TerminalTheme.muted
                        wrapMode: Text.Wrap
                    }
                    TerminalButton {
                        width: parent.width
                        text: root.ui.t("refresh")
                        onClicked: { root.controller.refreshCurrent(); root.notify("refreshed"); }
                    }
                    TerminalButton {
                        width: parent.width
                        text: root.ui.t("copyAll")
                        visible: root.controller.currentPrediction.status === "predicted"
                        enabled: root.controller.currentPrediction.status === "predicted"
                        onClicked: {
                            const codes = root.controller.currentPrediction.codes;
                            root.copy("ALPHA " + codes[0] + "\nBRAVO " + codes[1] + "\nCHARLIE " + codes[2]);
                        }
                    }
                }

                Column {
                    visible: root.page === "query"
                    width: parent.width
                    spacing: 12
                    TerminalText {
                        width: parent.width
                        text: root.ui.t("queryHelp")
                        font.pixelSize: 14
                        wrapMode: Text.Wrap
                    }
                    TerminalText { text: root.ui.t("zone"); color: TerminalTheme.muted; font.pixelSize: 14 }
                    RowLayout {
                        width: parent.width
                        spacing: 6
                        Repeater {
                            model: ["local", "utc", "beijing"]
                            delegate: TerminalButton {
                                required property string modelData
                                Layout.fillWidth: true
                                text: modelData === "utc" ? "UTC" : root.ui.t(modelData)
                                centered: true
                                highlighted: root.queryZone === modelData
                                onClicked: { root.queryZone = modelData; root.editQuery(); }
                            }
                        }
                    }
                    TerminalText { text: root.ui.t("dateTime"); color: TerminalTheme.muted; font.pixelSize: 14 }
                    TerminalField {
                        id: dateInput
                        width: parent.width
                        placeholderText: "YYYY-MM-DD HH:MM"
                        text: root.controller.nowInput(root.queryZone)
                        inputMask: "9999-99-99 99:99;_"
                        inputMethodHints: Qt.ImhDigitsOnly | Qt.ImhNoPredictiveText
                        Accessible.name: root.ui.t("dateTime")
                        onTextEdited: root.editQuery()
                        onAccepted: root.query()
                    }
                    RowLayout {
                        width: parent.width
                        TerminalButton {
                            Layout.fillWidth: true
                            text: root.ui.t("runQuery")
                            onClicked: root.query()
                        }
                        TerminalButton {
                            text: root.ui.t("useNow")
                            onClicked: { dateInput.text = root.controller.nowInput(root.queryZone); root.editQuery(); }
                        }
                    }
                    CodePanel {
                        visible: root.queryHasPrediction
                        width: parent.width
                        ui: root.ui
                        heading: root.ui.t("queryResult")
                        prediction: root.queryResult
                        onCopyRequested: text => root.copy(text)
                    }
                    TerminalText {
                        visible: !!root.queryResult.status && !root.queryHasPrediction
                        width: parent.width
                        text: root.ui.t(root.queryResult.status || "")
                        font.pixelSize: 14
                        color: TerminalTheme.bright
                        wrapMode: Text.Wrap
                        Accessible.role: Accessible.StaticText
                        Accessible.name: text
                    }
                    TerminalText {
                        visible: !root.queryResult.status
                        width: parent.width
                        text: root.ui.t("queryEmpty")
                        font.pixelSize: 14
                        color: TerminalTheme.muted
                        wrapMode: Text.Wrap
                    }
                }

                Column {
                    visible: root.page === "settings"
                    width: parent.width
                    spacing: 14
                    TerminalText { text: root.ui.t("language"); font.pixelSize: 16 }
                    RowLayout {
                        width: parent.width
                        TerminalButton {
                            Layout.fillWidth: true
                            text: "简体中文"
                            centered: true
                            highlighted: root.controller.language === "zh"
                            onClicked: root.controller.language = "zh"
                        }
                        TerminalButton {
                            Layout.fillWidth: true
                            text: "English"
                            centered: true
                            highlighted: root.controller.language === "en"
                            onClicked: root.controller.language = "en"
                        }
                    }
                    TerminalText {
                        width: parent.width
                        text: root.ui.t("languageHelp")
                        color: TerminalTheme.muted
                        font.pixelSize: 14
                        wrapMode: Text.Wrap
                    }
                    Rectangle { width: parent.width; height: 1; color: TerminalTheme.trace }
                    TerminalButton {
                        width: parent.width
                        text: root.ui.t(root.controller.minimalMode ? "enabled" : "disabled") + "  " + root.ui.t("minimal")
                        checkable: true
                        checked: root.controller.minimalMode
                        onToggled: root.controller.minimalMode = checked
                    }
                    TerminalText {
                        width: parent.width
                        text: root.ui.t("minimalHelp")
                        color: TerminalTheme.muted
                        font.pixelSize: 13
                        wrapMode: Text.Wrap
                    }
                    TerminalButton {
                        width: parent.width
                        text: root.ui.t("previewCurrent")
                        onClicked: root.page = "current"
                    }
                    Rectangle { width: parent.width; height: 1; color: TerminalTheme.trace }
                    TerminalButton {
                        width: parent.width
                        text: root.ui.t(root.controller.screenTexture ? "enabled" : "disabled") + "  " + root.ui.t("texture")
                        checkable: true
                        checked: root.controller.screenTexture
                        onToggled: root.controller.screenTexture = checked
                    }
                    TerminalText {
                        width: parent.width
                        text: root.ui.t("textureHelp")
                        color: TerminalTheme.muted
                        font.pixelSize: 14
                        wrapMode: Text.Wrap
                    }
                    TerminalButton {
                        width: parent.width
                        text: root.ui.t("replay")
                        onClicked: root.replayRequested()
                    }
                    TerminalText {
                        width: parent.width
                        text: root.ui.t(root.controller.settingsSaved ? "saved" : "saveFailed")
                        color: root.controller.settingsSaved ? TerminalTheme.muted : TerminalTheme.bright
                        font.pixelSize: 14
                        wrapMode: Text.Wrap
                    }
                }

                Column {
                    visible: root.page === "about"
                    width: parent.width
                    spacing: 20
                    TerminalText { text: "LONEDECRYPT / " + Qt.application.version; color: TerminalTheme.bright; font.pixelSize: 19 }
                    Repeater {
                        model: ["aboutText", "modelHelp", "credits"]
                        delegate: TerminalText {
                            required property string modelData
                            width: content.width
                            text: root.ui.t(modelData)
                            font.pixelSize: 14
                            wrapMode: Text.Wrap
                        }
                    }
                    TerminalText {
                        width: parent.width
                        text: root.ui.t("disclaimer")
                        font.pixelSize: 14
                        color: TerminalTheme.muted
                        wrapMode: Text.Wrap
                    }
                }
            }
        }

        TerminalText {
            Layout.fillWidth: true
            text: root.notice ? "> " + root.ui.t(root.notice) : "> " + root.ui.t("offline") + " / LOCAL ARCHIVE"
            color: root.notice ? TerminalTheme.bright : TerminalTheme.muted
            font.pixelSize: 14
            wrapMode: Text.Wrap
            Accessible.role: Accessible.StaticText
            Accessible.name: text
        }
    }
}
