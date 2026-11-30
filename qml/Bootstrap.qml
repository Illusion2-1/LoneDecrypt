pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: root

    // This sequence is fictional terminal dressing, not a hardware/core diagnostic.
    // The next screen can be mounted by the owner after finished().
    signal finished()
    // True once the viewer cut the sequence short instead of watching it through.
    property bool skipped: false
    readonly property string phase: sequence.phase
    readonly property int bufferedLineCount: output.count
    readonly property real transcriptBottom: transcript.y + transcript.height
    readonly property int textSize: width < 600 ? TerminalTheme.compactTextSize
                                               : TerminalTheme.textSize
    clip: true

    readonly property var script: [
        { text: "WELCOME TO ROBCO INDUSTRIES (TM) TERMLINK", compact: "ROBCO INDUSTRIES (TM) TERMLINK", tone: "bright", pause: 260 },
        { text: "", pause: 70 },
        { text: "RBIOS V.4.02  /  PERSONAL TERMINAL", compact: "RBIOS V.4.02 / TERMINAL 76", pause: 100 },
        { text: "BEGIN POWER-ON SELF TEST", pause: 240 },
        { text: "", pause: 30 },
        { text: "  [ OK ]  PROCESSOR ........ ROBCO RX-76", compact: "[ OK ] CPU ........... RX-76", pause: 110 },
        { text: "  [ OK ]  ROM CHECKSUM ..... 0xF076", compact: "[ OK ] ROM ........... 0xF076", pause: 130 },
        { text: "  [    ]  MEMORY CHECK ..... 16K / 64K", compact: "[    ] RAM ........... 16K / 64K", pause: 150 },
        { text: "  [    ]  MEMORY CHECK ..... 32K / 64K", compact: "[    ] RAM ........... 32K / 64K", replace: true, pause: 150 },
        { text: "  [    ]  MEMORY CHECK ..... 48K / 64K", compact: "[    ] RAM ........... 48K / 64K", replace: true, pause: 150 },
        { text: "  [ OK ]  MEMORY CHECK ..... 64K / 64K", compact: "[ OK ] RAM ........... 64K / 64K", replace: true, pause: 170 },
        { text: "  [ OK ]  DISPLAY .......... MONOCHROME", compact: "[ OK ] DISPLAY ....... MONO", pause: 90 },
        { text: "  [ OK ]  INPUT ............ TERMLINK", compact: "[ OK ] INPUT ......... TERMLINK", pause: 90 },
        { text: "  [ -- ]  NETWORK .......... OFFLINE", compact: "[ -- ] NETWORK ....... OFFLINE", tone: "muted", pause: 190 },
        { text: "", pause: 30 },
        { text: "SELF TEST COMPLETE. ALL SYSTEMS NOMINAL.", compact: "SELF TEST COMPLETE.", pause: 360 },
        { text: "", pause: 30 },
        { text: "> MOUNT LOCAL ARCHIVE", typed: true, pause: 100 },
        { text: "  ARCHIVE 76 ............... LOADED", compact: "ARCHIVE 76 ......... LOADED", pause: 120 },
        { text: "  RESIDENT PROGRAM ........ LONEDECRYPT", compact: "PROGRAM ........... LONEDECRYPT", pause: 150 },
        { text: "  OPERATING MODE .......... STANDALONE", compact: "MODE .............. STANDALONE", pause: 180 },
        { text: "", pause: 40 },
        { text: "> RUN LONEDECRYPT", typed: true, pause: 300 },
        { text: "", pause: 40 },
        { text: "LOCAL SESSION ESTABLISHED.", tone: "bright", pause: 450 }
    ]

    function restart(): void {
        warmup.stop();
        writer.stop();
        drain.stop();
        skipped = false;
        sequence.phase = "warmup";
        sequence.step = -1;
        sequence.characters = 0;
        sequence.drainProgress = 0;
        output.clear();
        warmup.start();
    }

    function skip(): void {
        if (phase === "draining" || phase === "ready")
            return;
        skipped = true;
        clearScreen();
    }

    function clearScreen(): void {
        warmup.stop();
        writer.stop();
        sequence.phase = "draining";
        drain.start();
    }

    QtObject {
        id: sequence
        property string phase: "warmup"
        property int step: -1
        property int characters: 0
        property real drainProgress: 0

        function next(): void {
            step += 1;
            characters = 0;
            if (step >= root.script.length) {
                root.clearScreen();
                return;
            }
            const entry = root.script[step];
            if (entry.replace) {
                output.setProperty(output.count - 1, "entryIndex", step);
                output.setProperty(output.count - 1, "revealedCharacters", entry.text.length);
                writer.interval = entry.pause;
            } else {
                output.append({ entryIndex: step, revealedCharacters: 0 });
                writer.interval = entry.typed ? 35 : 16;
            }
            writer.start();
        }

        function tick(): void {
            const entry = root.script[step];
            if (entry.replace || characters >= entry.text.length) {
                next();
                return;
            }
            characters = Math.min(entry.text.length, characters + (entry.typed ? 1 : 6));
            output.setProperty(output.count - 1, "revealedCharacters", characters);
            writer.interval = characters === entry.text.length ? entry.pause
                                                               : (entry.typed ? 35 : 16);
            writer.start();
        }
    }

    ListModel { id: output }

    Timer {
        id: warmup
        interval: TerminalTheme.warmupDuration
        onTriggered: {
            sequence.phase = "booting";
            sequence.next();
        }
    }

    Timer {
        id: writer
        onTriggered: sequence.tick()
    }

    NumberAnimation {
        id: drain
        target: sequence
        property: "drainProgress"
        from: 0
        to: 1
        duration: TerminalTheme.drainDuration
        easing.type: Easing.InOutQuad
        onFinished: {
            // Clear only once every glyph has scrolled beyond the clipped viewport.
            output.clear();
            sequence.phase = "ready";
            root.finished();
        }
    }

    Column {
        id: transcript
        width: root.width
        y: Math.min(0, root.height - height)
           - sequence.drainProgress * (Math.max(root.height, height) + root.textSize * 2)

        Repeater {
            model: output
            delegate: TerminalText {
                required property int entryIndex
                required property int revealedCharacters
                required property int index
                readonly property var entry: root.script[entryIndex]
                readonly property string lineText: root.width < 420 && entry.compact
                                                   ? entry.compact : entry.text
                width: transcript.width
                font.pixelSize: root.textSize
                wrapMode: Text.Wrap
                text: lineText.slice(0, revealedCharacters)
                      + (index === output.count - 1 && root.phase === "booting" ? "\u2588" : " ")
                color: entry.tone === "bright" ? TerminalTheme.bright
                     : entry.tone === "muted" ? TerminalTheme.muted : TerminalTheme.phosphor
            }
        }
    }

    Rectangle {
        width: Math.round(root.textSize * 0.6)
        height: root.textSize + 1
        y: 3
        color: TerminalTheme.phosphor
        visible: root.phase === "ready" && cursorClock.on
    }

    Timer {
        id: cursorClock
        property bool on: true
        interval: TerminalTheme.cursorInterval
        repeat: true
        running: root.phase === "ready" && root.visible
        onRunningChanged: on = true
        onTriggered: on = !on
    }

    Component.onCompleted: restart()
}
