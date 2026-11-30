pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

ApplicationWindow {
    id: window
    width: 1100
    height: 720
    minimumWidth: Qt.platform.os === "android" ? 0 : 360
    minimumHeight: Qt.platform.os === "android" ? 0 : 400
    visible: true
    title: Qt.application.name
    color: TerminalTheme.housing

    AppController { id: appController }
    UiText { id: translations; language: appController.language }

    readonly property bool compact: width < 600 || height < 480
    readonly property bool touchControls: width < 600 || Qt.platform.os === "android"
    readonly property int bezel: compact ? 12 : 26
    readonly property Bootstrap boot: bootLoader.item as Bootstrap
    readonly property bool bootstrapComplete: !bootLoader.active

    function enterApplication(animated: bool): void {
        workspace.page = appController.minimalMode ? "current" : "menu";
        appController.refreshCurrent();
        bootLoader.active = false;
        terminalContent.forceActiveFocus();
        // The cleared screen hands over to the program, which prints itself in.
        workspace.enter(animated);
    }
    function goBack(): void {
        if (InputMethod.visible) InputMethod.hide();
        else if (window.boot) window.boot.skip();
        else workspace.back();
    }
    Component.onCompleted: {
        // Snapshot the preference: changing it in Settings must not restart the UI.
        if (appController.minimalMode) enterApplication(false);
        else bootLoader.active = true;
    }

    Shortcut {
        sequence: "Esc"
        onActivated: window.goBack()
    }

    Shortcut {
        sequence: "F5"
        onActivated: {
            if (window.boot) window.boot.restart();
            else workspace.recalculate();
        }
    }

    Rectangle {
        id: monitor
        anchors.fill: parent
        anchors.margins: window.bezel
        anchors.bottomMargin: window.compact ? 50 : 62
        radius: window.compact ? 14 : 22
        color: "#030703"
        border.color: "#35402e"

        Rectangle {
            id: screen
            anchors.fill: parent
            anchors.margins: 7
            radius: monitor.radius - 4
            color: TerminalTheme.glass
            border.color: TerminalTheme.trace

            FocusScope {
                id: terminalContent
                anchors.fill: parent
                anchors.margins: window.compact ? 18 : 34
                focus: true
                Keys.onReleased: event => {
                    if (event.key === Qt.Key_Back
                            && (InputMethod.visible || bootLoader.active || workspace.introducing
                                || workspace.page !== "menu")) {
                        window.goBack();
                        event.accepted = true;
                    }
                }

                TerminalWorkspace {
                    id: workspace
                    anchors.fill: parent
                    visible: !bootLoader.active
                    focus: true
                    controller: appController
                    ui: translations
                    onReplayRequested: bootLoader.active = true
                }
                Loader {
                    id: bootLoader
                    anchors.fill: parent
                    active: false
                    sourceComponent: Bootstrap {
                        opacity: phase === "warmup" ? 0 : 1
                        Behavior on opacity { NumberAnimation { duration: 220 } }
                        onFinished: window.enterApplication(!skipped)
                    }
                }
            }

            // Static, low-contrast CRT treatment works with software rendering too.
            Canvas {
                id: glassOverlay
                anchors.fill: parent
                visible: appController.screenTexture
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d");
                    ctx.clearRect(0, 0, width, height);
                    ctx.fillStyle = "rgba(0, 0, 0, 0.13)";
                    for (let y = 0; y < height; y += 3)
                        ctx.fillRect(0, y, width, 1);
                    const vignette = ctx.createRadialGradient(width * 0.5, height * 0.46,
                                                              width * 0.15,
                                                              width * 0.5, height * 0.5,
                                                              Math.max(width, height) * 0.7);
                    vignette.addColorStop(0, "rgba(0, 0, 0, 0)");
                    vignette.addColorStop(1, "rgba(0, 0, 0, 0.48)");
                    ctx.fillStyle = vignette;
                    ctx.fillRect(0, 0, width, height);
                }
            }

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.85
                height: 1
                color: TerminalTheme.phosphor
                opacity: window.boot && window.boot.phase === "warmup" ? 0.35 : 0
                Behavior on opacity { NumberAnimation { duration: 180 } }
            }
        }
    }

    Item {
        anchors.top: monitor.bottom
        anchors.bottom: parent.bottom
        anchors.left: monitor.left
        anchors.right: monitor.right

        TerminalText {
            anchors.left: parent.left
            anchors.leftMargin: 7
            anchors.verticalCenter: parent.verticalCenter
            text: window.compact ? "ROBCO" : "ROBCO  INDUSTRIES"
            font.pixelSize: window.compact ? 10 : 11
            font.letterSpacing: window.compact ? 1 : 2
            color: TerminalTheme.muted
            opacity: 0.65
            style: Text.Normal
        }

        Row {
            anchors.centerIn: parent
            spacing: window.compact ? 8 : 24

            Button {
                id: skipButton
                visible: !window.bootstrapComplete
                enabled: window.boot && window.boot.phase !== "draining"
                text: (window.touchControls ? "" : "[ESC] ") + translations.t("skip")
                Accessible.name: qsTr("Skip boot sequence")
                onClicked: if (window.boot) window.boot.skip()
                padding: 6
                implicitWidth: Math.max(window.touchControls ? 48 : 0, implicitContentWidth + leftPadding + rightPadding)
                implicitHeight: Math.max(window.touchControls ? 48 : 0, implicitContentHeight + topPadding + bottomPadding)
                contentItem: TerminalText {
                    text: skipButton.text
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: skipButton.hovered || skipButton.visualFocus ? TerminalTheme.bright : TerminalTheme.muted
                    opacity: skipButton.enabled ? 0.8 : 0.3
                    style: Text.Normal
                }
                background: Rectangle {
                    color: "transparent"
                    border.color: skipButton.visualFocus ? TerminalTheme.muted : "transparent"
                }
            }

            Button {
                id: rebootButton
                visible: !window.bootstrapComplete
                text: (window.touchControls ? "" : "[F5] ") + translations.t("reboot")
                Accessible.name: qsTr("Replay boot sequence")
                onClicked: if (window.boot) window.boot.restart()
                padding: 6
                implicitWidth: Math.max(window.touchControls ? 48 : 0, implicitContentWidth + leftPadding + rightPadding)
                implicitHeight: Math.max(window.touchControls ? 48 : 0, implicitContentHeight + topPadding + bottomPadding)
                contentItem: TerminalText {
                    text: rebootButton.text
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: rebootButton.hovered || rebootButton.visualFocus ? TerminalTheme.bright : TerminalTheme.muted
                    opacity: 0.8
                    style: Text.Normal
                }
                background: Rectangle {
                    color: "transparent"
                    border.color: rebootButton.visualFocus ? TerminalTheme.muted : "transparent"
                }
            }
        }

        Row {
            anchors.right: parent.right
            anchors.rightMargin: 9
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 5
                height: 5
                radius: 2.5
                color: TerminalTheme.phosphor
                opacity: window.boot && window.boot.phase === "warmup" ? 0.3 : 0.8
            }

            TerminalText {
                text: window.compact ? "PWR" : "POWER"
                font.pixelSize: 10
                font.letterSpacing: 1
                color: TerminalTheme.muted
                opacity: 0.65
                style: Text.Normal
            }
        }
    }
}
