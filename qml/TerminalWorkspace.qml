pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Templates as T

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

    readonly property bool compact: width < 520
    readonly property var banner: height < 360 ? []
        : compact ? ["ROBCO INDUSTRIES (TM) TERMLINK"]
                  : ["ROBCO INDUSTRIES UNIFIED OPERATING SYSTEM", "COPYRIGHT 2075-2077 ROBCO INDUSTRIES"]
    readonly property string title: "-" + (page === "menu" || page === "current" ? "LONEDECRYPT"
                                                                                  : ui.t(page)) + "-"

    // The screen prints top-down: everything below printedY is still blank.
    property bool printing: false
    property real printedY: 0
    property real bannerProgress: 99
    property bool introducing: false
    // True while the selection bar is driven by keys, so it follows page changes.
    property bool keyboardCursor: false
    property string shownPage: "menu"
    property string previousPage: ""
    readonly property Item cursorItem: Window.activeFocusItem

    function back(): bool {
        if (introducing) {
            finishPrint(true);
            return true;
        }
        if (page === "menu") return false;
        page = "menu";
        return true;
    }
    function notify(text: string): void {
        notice = text;
        noticeTimer.restart();
    }
    function copy(label: string, text: string): void {
        controller.copyText(text);
        notify(ui.t("copied").arg(label));
    }
    function query(): void {
        InputMethod.hide();
        queryResult = controller.predictForText(dateInput.text, queryZone);
        queryPanel.decrypt(TerminalTheme.queryDecryptDuration);
        querySection.forceLayout();
        content.forceLayout();
        reveal(queryHasPrediction ? queryPanel : queryError);
    }
    function editQuery(): void {
        queryResult = ({});
    }
    function recalculate(): void {
        controller.refreshCurrent();
        if (!currentPanel.visible) return;
        currentPanel.decrypt(TerminalTheme.queryDecryptDuration);
        notify(ui.t("refreshed"));
    }

    // Boot hand-off: the header types in, the page prints, then the codes resolve.
    function enter(animated: bool): void {
        finishPrint(true);
        if (!animated) {
            keyboardCursor = !TerminalTheme.touch && page === "menu";
            placeCursor();
            return;
        }
        scroller.contentY = 0;
        printedY = 0;
        printing = true;
        introducing = true;
        bannerProgress = 0;
        placeCursor();
        bannerTyping.restart();
    }
    function printPage(interval: int): void {
        printedY = 0;
        printing = true;
        printer.interval = interval;
        printer.restart();
    }
    function finishPrint(settle: bool): void {
        bannerTyping.stop();
        printer.stop();
        bannerProgress = 99;
        printing = false;
        if (settle) {
            currentPanel.settle();
            queryPanel.settle();
        }
        if (introducing) {
            introducing = false;
            keyboardCursor = !TerminalTheme.touch;
        }
        placeCursor();
    }
    function collectStops(item: Item, stops: var): void {
        for (let i = 0; i < item.children.length; ++i) {
            const child = item.children[i];
            if (!child.visible || child.height <= 0) continue;
            if (child.printsChildren) collectStops(child, stops);
            else stops.push(child.mapToItem(content, 0, child.height).y);
        }
    }
    function printNext(): void {
        const stops = [];
        collectStops(content, stops);
        // Rows sharing a screen line differ by a few pixels; print them as one.
        const next = Math.min(...stops.filter(y => y > printedY + 10));
        if (next > scroller.contentY + scroller.height) finishPrint(false);
        else printedY = next;
    }
    function reveal(item: Item): void {
        const top = item.mapToItem(content, 0, 0).y;
        const bottom = top + item.height;
        if (top < scroller.contentY)
            scroller.contentY = Math.max(0, top - 8);
        else if (bottom > scroller.contentY + scroller.height)
            scroller.contentY = Math.min(top - 8, bottom - scroller.height + 8);
    }
    function placeCursor(): void {
        const held = Window.activeFocusItem;
        if (keyboardCursor && !printing) {
            const row = page === "query" ? dateInput
                      : page !== "menu" ? content.nextItemInFocusChain(true)
                      : previousPage === "settings" ? settingsEntry
                      : previousPage === "about" ? aboutEntry : queryEntry;
            row.forceActiveFocus(Qt.TabFocusReason);
        } else {
            // A hidden or still unprinted row must not receive keys.
            if (held && held !== root) held.focus = false;
            forceActiveFocus();
        }
    }
    function moveCursor(forward: bool): void {
        (cursorItem ?? root).nextItemInFocusChain(forward).forceActiveFocus(Qt.TabFocusReason);
    }

    onPageChanged: {
        previousPage = shownPage;
        shownPage = page;
        scroller.contentY = 0;
        notice = "";
        InputMethod.hide();
        if (page === "menu" || page === "current") controller.refreshCurrent();
        if (introducing) finishPrint(true);
        printPage(TerminalTheme.pageLineInterval);
        Qt.callLater(placeCursor);
    }
    onCursorItemChanged: {
        const row = cursorItem as T.AbstractButton;
        if (row) keyboardCursor = row.visualFocus;
        let ancestor = cursorItem;
        while (ancestor && ancestor !== content) ancestor = ancestor.parent;
        // Rows that took focus from a moving pointer stay put under it.
        if (ancestor && (!row || row.visualFocus)) reveal(cursorItem);
    }
    Keys.onPressed: event => {
        if (!visible) return;
        if (printing) {
            finishPrint(true);
            event.accepted = true;
        } else if (event.key === Qt.Key_Down || event.key === Qt.Key_Up) {
            moveCursor(event.key === Qt.Key_Down);
            event.accepted = true;
        }
    }

    Timer { id: noticeTimer; interval: 2400; onTriggered: root.notice = "" }
    Timer { id: printer; repeat: true; onTriggered: root.printNext() }
    NumberAnimation {
        id: bannerTyping
        target: root
        property: "bannerProgress"
        from: 0
        to: root.banner.length + 1
        duration: (root.banner.join("").length + root.title.length) * TerminalTheme.typeInterval
        onFinished: {
            root.printPage(TerminalTheme.introLineInterval);
            currentPanel.decrypt(TerminalTheme.decryptDuration);
        }
    }
    Timer {
        id: cursorClock
        property bool on: true
        interval: TerminalTheme.cursorInterval
        repeat: true
        running: root.visible
        onTriggered: on = !on
    }
    Shortcut { sequence: "1"; enabled: root.visible && root.page === "menu"; onActivated: root.page = "query" }
    Shortcut { sequence: "2"; enabled: root.visible && root.page === "menu"; onActivated: root.page = "settings" }
    Shortcut { sequence: "3"; enabled: root.visible && root.page === "menu"; onActivated: root.page = "about" }

    component BannerLine: TerminalText {
        id: line
        property real progress: 1
        readonly property real typed: Math.floor(Math.max(0, Math.min(1, progress)) * text.length)
                                      / Math.max(1, text.length)
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        Rectangle {
            visible: line.typed < 1
            x: (line.width - line.contentWidth) / 2 + line.typed * line.contentWidth - 1
            width: line.width - x
            height: line.height
            color: TerminalTheme.glass
        }
    }
    component Label: TerminalText {
        font.pixelSize: TerminalTheme.smallTextSize
        color: TerminalTheme.muted
    }
    component Choice: TerminalButton {
        property bool chosen: false
        property string name: ""
        text: (chosen ? "(*) " : "( ) ") + name
        highlighted: chosen
        Accessible.name: name
        Accessible.checkable: true
        Accessible.checked: chosen
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        Column {
            Layout.fillWidth: true
            Repeater {
                model: root.banner
                delegate: BannerLine {
                    required property string modelData
                    required property int index
                    width: parent.width
                    text: modelData
                    progress: root.bannerProgress - index
                    font.pixelSize: 13
                    color: TerminalTheme.muted
                }
            }
            Item {
                width: parent.width
                height: Math.max(TerminalTheme.rowHeight, heading.height)
                TerminalButton {
                    id: backButton
                    visible: root.page !== "menu"
                    enabled: !root.introducing
                    opacity: root.introducing ? 0 : 1
                    x: TerminalTheme.rowBleed
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.ui.t(root.page === "current" ? "menuBack" : "back")
                    onClicked: root.back()
                }
                BannerLine {
                    id: heading
                    readonly property real side: backButton.visible ? backButton.x + backButton.width + 12 : 0
                    // Centred on the screen while it fits beside the back row.
                    readonly property bool balanced: implicitWidth <= parent.width - side * 2
                    x: side
                    width: parent.width - side - (balanced ? side : 0)
                    anchors.verticalCenter: parent.verticalCenter
                    text: root.title
                    font.pixelSize: root.compact ? 15 : TerminalTheme.textSize
                    progress: root.bannerProgress - root.banner.length
                    color: TerminalTheme.bright
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Flickable {
                id: scroller
                anchors.fill: parent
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
                    x: TerminalTheme.rowBleed
                    width: scroller.width - TerminalTheme.rowBleed * 2
                    spacing: 14

                    CodePanel {
                        id: currentPanel
                        visible: root.page === "menu" || root.page === "current"
                        width: parent.width
                        ui: root.ui
                        prediction: root.controller.currentPrediction
                        onCopyRequested: (label, text) => root.copy(label, text)
                    }

                    Column {
                        visible: root.page === "menu"
                        readonly property bool printsChildren: true
                        width: parent.width
                        TerminalButton {
                            id: queryEntry
                            width: parent.width
                            text: "[1] " + root.ui.t("query")
                            textSize: TerminalTheme.textSize
                            onClicked: root.page = "query"
                        }
                        TerminalButton {
                            id: settingsEntry
                            width: parent.width
                            text: "[2] " + root.ui.t("settings")
                            textSize: TerminalTheme.textSize
                            onClicked: root.page = "settings"
                        }
                        TerminalButton {
                            id: aboutEntry
                            width: parent.width
                            text: "[3] " + root.ui.t("about")
                            textSize: TerminalTheme.textSize
                            onClicked: root.page = "about"
                        }
                    }

                    TerminalButton {
                        visible: root.page === "current"
                        width: parent.width
                        text: root.ui.t("refresh")
                        value: root.ui.t("refreshValue")
                        onClicked: root.recalculate()
                    }

                    Column {
                        id: querySection
                        visible: root.page === "query"
                        readonly property bool printsChildren: true
                        width: parent.width
                        spacing: 4
                        GridLayout {
                            readonly property bool printsChildren: true
                            width: parent.width
                            columns: root.compact ? 1 : 2
                            columnSpacing: 32
                            rowSpacing: 0
                            Label { text: root.ui.t("zone") }
                            Row {
                                Layout.fillWidth: true
                                spacing: root.compact ? 20 : 32
                                Repeater {
                                    model: ["local", "utc", "beijing"]
                                    delegate: Choice {
                                        required property string modelData
                                        name: modelData === "utc" ? "UTC" : root.ui.t(modelData)
                                        chosen: root.queryZone === modelData
                                        onClicked: { root.queryZone = modelData; root.editQuery(); }
                                    }
                                }
                            }
                            Label { text: root.ui.t("dateTime") }
                            TerminalField {
                                id: dateInput
                                Layout.fillWidth: true
                                placeholderText: "YYYY-MM-DD HH:MM"
                                text: root.controller.nowInput(root.queryZone)
                                inputMask: "9999-99-99 99:99;_"
                                inputMethodHints: Qt.ImhDigitsOnly | Qt.ImhNoPredictiveText
                                Accessible.name: root.ui.t("dateTime")
                                onTextEdited: root.editQuery()
                                onAccepted: root.query()
                            }
                        }
                        Item { width: 1; height: 6 }
                        TerminalButton {
                            width: parent.width
                            text: root.ui.t("runQuery")
                            onClicked: root.query()
                        }
                        TerminalButton {
                            width: parent.width
                            text: root.ui.t("useNow")
                            onClicked: { dateInput.text = root.controller.nowInput(root.queryZone); root.editQuery(); }
                        }
                        Item { width: 1; height: 10 }
                        CodePanel {
                            id: queryPanel
                            visible: root.queryHasPrediction
                            width: parent.width
                            ui: root.ui
                            heading: root.ui.t("queryResult")
                            prediction: root.queryResult
                            onCopyRequested: (label, text) => root.copy(label, text)
                        }
                        TerminalText {
                            id: queryError
                            visible: !!root.queryResult.status && !root.queryHasPrediction
                            width: parent.width
                            text: root.ui.t(root.queryResult.status || "")
                            font.pixelSize: TerminalTheme.smallTextSize
                            color: TerminalTheme.caution
                            wrapMode: Text.Wrap
                            Accessible.role: Accessible.StaticText
                            Accessible.name: text
                        }
                    }

                    Column {
                        visible: root.page === "settings"
                        readonly property bool printsChildren: true
                        width: parent.width
                        GridLayout {
                            width: parent.width
                            columns: root.compact ? 1 : 2
                            columnSpacing: 32
                            rowSpacing: 0
                            Label { text: root.ui.t("language") }
                            Row {
                                Layout.fillWidth: true
                                spacing: root.compact ? 20 : 32
                                Choice {
                                    name: "简体中文"
                                    chosen: root.controller.language === "zh"
                                    onClicked: root.controller.language = "zh"
                                }
                                Choice {
                                    name: "English"
                                    chosen: root.controller.language === "en"
                                    onClicked: root.controller.language = "en"
                                }
                            }
                        }
                        TerminalButton {
                            width: parent.width
                            text: root.ui.t("texture")
                            value: root.ui.t(root.controller.screenTexture ? "on" : "off")
                            Accessible.checkable: true
                            Accessible.checked: root.controller.screenTexture
                            onClicked: root.controller.screenTexture = !root.controller.screenTexture
                        }
                        TerminalButton {
                            width: parent.width
                            text: root.ui.t("minimal")
                            value: root.ui.t(root.controller.minimalMode ? "on" : "off")
                            Accessible.checkable: true
                            Accessible.checked: root.controller.minimalMode
                            onClicked: root.controller.minimalMode = !root.controller.minimalMode
                        }
                        Label {
                            width: parent.width
                            text: root.ui.t("minimalHelp")
                            wrapMode: Text.Wrap
                        }
                        Item { width: 1; height: 10 }
                        TerminalButton {
                            width: parent.width
                            text: root.ui.t("previewCurrent")
                            onClicked: root.page = "current"
                        }
                        TerminalButton {
                            width: parent.width
                            text: root.ui.t("replay")
                            onClicked: {
                                // The hidden row must not keep receiving keys during the boot.
                                focus = false;
                                root.replayRequested();
                            }
                        }
                        TerminalText {
                            visible: !root.controller.settingsSaved
                            width: parent.width
                            text: root.ui.t("saveFailed")
                            color: TerminalTheme.caution
                            font.pixelSize: TerminalTheme.smallTextSize
                            wrapMode: Text.Wrap
                        }
                    }

                    Column {
                        visible: root.page === "about"
                        readonly property bool printsChildren: true
                        width: parent.width
                        spacing: 4
                        TerminalText {
                            width: parent.width
                            text: root.ui.t("aboutTitle")
                            color: TerminalTheme.bright
                            wrapMode: Text.Wrap
                        }
                        TerminalReadout {
                            width: parent.width
                            labelWidth: 150
                            label: root.ui.t("version")
                            value: Qt.application.version
                        }
                        Repeater {
                            model: ["purpose", "method", "tiers", "data", "license", "font", "legal"]
                            delegate: TerminalReadout {
                                required property string modelData
                                width: content.width
                                labelWidth: 150
                                label: root.ui.t(modelData + "Label")
                                value: root.ui.t(modelData)
                            }
                        }
                    }
                }
            }

            Rectangle {
                id: unprinted
                visible: root.printing
                y: Math.max(0, Math.min(parent.height, root.printedY - scroller.contentY))
                width: parent.width
                height: parent.height - y
                color: TerminalTheme.glass
                Rectangle {
                    x: TerminalTheme.rowBleed
                    y: 6
                    width: 9
                    height: TerminalTheme.textSize
                    color: TerminalTheme.phosphor
                    visible: unprinted.height > height + 4 && !bannerTyping.running
                }
            }
            MouseArea {
                anchors.fill: parent
                enabled: root.printing
                onPressed: root.finishPrint(true)
            }
        }

        Row {
            Layout.fillWidth: true
            Layout.leftMargin: TerminalTheme.rowBleed
            opacity: root.introducing ? 0 : 1
            spacing: 6
            TerminalText {
                id: status
                width: Math.min(implicitWidth, parent.width - 20)
                text: "> " + (root.notice || root.ui.t("link"))
                color: root.notice ? TerminalTheme.bright : TerminalTheme.muted
                font.pixelSize: TerminalTheme.smallTextSize
                elide: Text.ElideRight
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            Rectangle {
                y: 4
                width: 8
                height: TerminalTheme.smallTextSize
                color: status.color
                visible: cursorClock.on && !root.printing
            }
        }
    }
}
