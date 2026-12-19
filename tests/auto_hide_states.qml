import QtQuick
import Quickshell
import Quickshell.Io
import Quickshell.Services.Mpris
import IslandBackend
import "auto_hide_states.js" as Registry

// Run by auto_hide_states_tests.py with islandAutoHideDelayMs 300.
ShellRoot {
    id: test
    readonly property string scenario: Quickshell.env("AUTOHIDE_CASE")
    property int checks: 0
    property int zoneAtStart: -1
    property real progressAtStart: -1
    property int progressChanges: 0
    property int step: 0
    property bool failed: false
    // leftOfClock() at an earlier step, and the widest music section drawn in the current track.
    property real areaLeft: 0
    property real widestLine: 0

    function watch() {
        return Registry.watches[0];
    }

    function shown() {
        return island.autoHideTargetVisible;
    }

    function check(value, message) {
        if (!value) {
            console.error("AUTOHIDE_TEST_FAIL " + scenario + ": " + message);
            failed = true;
            Qt.quit();
            return;
        }
        checks++;
    }

    function cover(covered) {
        watch().covered = covered;
    }

    // As the pointer entering the capsule.
    function hover() {
        const find = item => item.suppressNextClick !== undefined ? item
            : Array.from(item.children).reduce((found, child) => found || find(child), null);
        find(watch().container).entered();
    }

    // The resting capsule's layer, whose sections the cover area adds up.
    function resting() {
        const find = item => item.widestLeftSectionWidth !== undefined ? item
            : Array.from(item.children).reduce((found, child) => found || find(child), null);
        return find(watch().container);
    }

    // The island's player state, whose track the music title comes from.
    function media() {
        const find = item => item.restingText !== undefined ? item
            : Array.from(item.children).reduce((found, child) => found || find(child), null);
        return find(watch().container);
    }

    // How far left of the clock the cover area reaches.
    function leftOfClock() {
        return island.screen.width * island.userConfig.islandPositionX / 100 - resting().centerSectionWidth / 2 - island.coverArea.x;
    }

    // Whether the cover area reaches `width` px left of the clock.
    function coversLeft(width) {
        return Math.abs(leftOfClock() - width) < 0.5;
    }

    // A player playing `title`, as the island's player state holds it.
    function playing(title) {
        return { trackTitle: title, playbackState: MprisPlaybackState.Playing };
    }

    // After another lyric line of the same track: the cover area as wide as the widest line drawn
    // in it, so never narrower than before, and never wider than the widest music section.
    function checkLine() {
        const line = "\"" + resting().musicText.slice(0, 20) + "\"";
        test.widestLine = Math.max(test.widestLine, resting().leftSectionWidth);
        check(coversLeft(test.widestLine), line + ": the cover area as wide as the widest line of the track");
        check(leftOfClock() > test.areaLeft - 0.5, line + ": the cover area no narrower than before");
        check(leftOfClock() < resting().widestLeftSectionWidth + 0.5, line + ": the cover area no wider than at its widest");
        test.areaLeft = leftOfClock();
    }

    // Lyric lines of one track, short and long by turns, one of them longer than the island has room for.
    readonly property var lyricLines: ["A medium line", "Song", "An even longer lyric line than that one", "Oh",
        "A medium line", "La la la ".repeat(20), "Song", "A medium line", "Oh", "Hi"]

    function notify(timeoutMs) {
        island.presentNotificationRecord({ id: 7, appName: "Test", summary: "Hello", body: "", expireTimeoutMs: timeoutMs }, "popup");
    }

    // Hidden by IPC, the island shows for these and is gone again after them.
    readonly property var panelsWhileHidden: [
        ["toggleGlanceWindow", "closeGlanceWindow"], ["showGlanceWindow", "closeGlanceWindow"],
        ["togglePrivacyHudWindow", "closePrivacyHudWindow"], ["showPrivacyHudWindow", "closePrivacyHudWindow"]
    ].reduce((steps, [open, close]) => steps.concat([
        [450, () => island[open]()],
        [300, () => { check(shown(), "hidden by IPC: shown by " + open); island[close](); }],
        [450, () => check(!shown(), "a hide by IPC holds after " + open)],
    ]), [[50, () => island.hideIslandWindow()]]).concat([
        [50, () => { island.toggleControlCenterWindow(); island.controlCenterRef.wifiPendingPasswordSsid = "Test"; }],
        [300, () => {
            check(shown(), "hidden by IPC: the control center shows with a password prompt");
            island.controlCenterRef.wifiPendingPasswordSsid = "";
            island.toggleControlCenterWindow();
        }],
        [450, () => check(!shown(), "a hide by IPC holds after a password prompt")],
    ])

    // Each step runs the given time after the one before.
    readonly property var scenarios: ({
        "smart": [
            [300, () => {
                check(shown() && zoneAtStart === 0 && !island.exclusiveZoneTargetActive, "uncovered: shown, no reserved space");
                check(island.autoHideRevealHeight === 0, "uncovered: no reveal strip");
                watch().pointerInside = true;
                cover(true);
            }],
            [500, () => { check(shown(), "covered with the pointer on it: stays"); watch().pointerInside = false; }],
            [100, () => check(shown(), "pointer gone: waits for the delay")],
            [350, () => { check(!shown(), "pointer gone: hides after the delay"); cover(false); }],
            [50, () => { check(shown(), "uncovered: back"); cover(true); }],
            [50, () => {
                check(!shown(), "covered: hides at once, not after the delay");
                check(island.autoHideRevealHeight === (island.outputBeyondEdge ? 10 : 2), "covered: a 2 px reveal strip, 10 with a screen beyond the edge");
            }],
            [250, () => { check(island.autoHideProgress === 0, "covered: slid out"); cover(false); }],
            [50, () => {
                check(shown() && island.autoHideProgress > 0.3, "uncovered: slides in, fast at first");
                island.hideIslandWindow();
            }],
            [50, () => { check(!shown(), "hidden by IPC"); cover(true); }],
            [50, () => { check(!shown(), "hidden by IPC, covered"); cover(false); }],
            [50, () => { check(!shown(), "a hide by IPC holds after uncovering"); cover(true); island.showIslandWindow(); }],
            [50, () => { check(shown(), "covered: shown by IPC"); island.hideIslandWindow(); }],
            [50, () => { check(!shown(), "covered: hidden by IPC"); cover(false); }],
            [50, () => { check(!shown(), "a hide by IPC while covered holds after uncovering"); island.showIslandWindow(); }],
            [50, () => { check(shown(), "shown by IPC"); watch().pointerInside = true; cover(true); }],
            [50, () => { watch().pointerInside = false; }],
            [100, () => cover(false)],
            [450, () => {
                check(shown(), "a hide timer started while covered does not fire after uncovering");
                cover(true);
            }],
            [50, () => {
                check(!shown() && island.autoHideProgress > 0.8, "covered: slides away, slowly at first");
                island.toggleControlCenterWindow();
            }],
            [300, () => {
                check(shown(), "covered: the control center shows");
                check(!island.exclusiveZoneTargetActive, "covered: the control center reserves no space");
                island.toggleControlCenterWindow();
            }],
            [450, () => { check(!shown(), "covered: closing the control center slides the island away"); cover(false); }],
            [50, () => island.toggleControlCenterWindow()],
            [300, () => { check(shown(), "uncovered: the control center shows"); cover(true); }],
            [300, () => { check(shown(), "covered while open: stays"); island.toggleControlCenterWindow(); }],
            [450, () => { check(!shown(), "covered: closing slides the island away"); notify(500); }],
            [150, () => {
                check(shown(), "covered: a notification shows");
                check(!island.exclusiveZoneTargetActive, "covered: a notification reserves no space");
            }],
            [900, () => { check(!shown(), "covered: the notification slides away"); cover(false); }],
            [50, () => notify(500)],
            [150, () => check(shown() && !island.exclusiveZoneTargetActive, "uncovered: a notification reserves no space")],
            [900, () => {
                check(shown(), "uncovered: the island stays after the notification");
                watch().container.restingMusicVisible = true;
                cover(true);
            }],
            [100, () => {
                check(!shown(), "covered: music does not keep the island, even with keep-activities");
                island.hideIslandWindow();
                island.toggleControlCenterWindow();
            }],
            [300, () => {
                check(shown(), "covered, hidden by IPC: the control center shows");
                hover();
                island.toggleControlCenterWindow();
            }],
            [450, () => { check(!shown(), "covered: closing slides the island away"); cover(false); }],
            [50, () => check(!shown(), "a hide by IPC while covered holds after a hovered panel and uncovering")],
        ].concat(panelsWhileHidden),
        "covered-at-start": [
            [400, () => {
                check(!shown() && progressAtStart === 0 && progressChanges === 0, "covered at start: hidden from the first frame");
                check(zoneAtStart === 0, "covered at start: no reserved space");
                cover(false);
            }],
            [50, () => check(shown(), "uncovered: shown")],
        ],
        "music-at-start": [
            [400, () => check(!shown() && progressAtStart === 0 && progressChanges === 0,
                "covered over the music section at start: hidden from the first frame")],
        ],
        "music-title": [
            [300, () => {
                check(coversLeft(0), "no music: the cover area starts at the clock");
                media().activePlayer = playing("A somewhat longer first track");
            }],
            [50, () => {
                check(coversLeft(resting().leftSectionWidth), "a player plays: the cover area as wide as the drawn title");
                test.areaLeft = leftOfClock();
                media().activePlayer = null;
                check(coversLeft(resting().leftSectionWidth), "a player quits: at once the cover area as wide as the cover and bars drawn");
                check(leftOfClock() < resting().widestLeftSectionWidth - 0.5, "a player quits: the cover area not at its widest");
            }],
            [50, () => {
                check(resting().musicVisible && resting().musicText === "", "a player that quit: its cover and bars stay a moment, without a title");
                check(coversLeft(resting().leftSectionWidth), "a player that quit: the cover area as wide as the cover and bars drawn");
                check(leftOfClock() < test.areaLeft - 0.5, "a player that quit: the cover area narrower than with its title");
            }],
            // The music section goes 2 s after its player quit.
            [2500, () => {
                check(coversLeft(0), "the music section gone after the player quit: the cover area starts at the clock");
                // From here the music section is shown by hand, for players that do not play.
                watch().container.restingMusicVisible = true;
                media().activePlayer = { trackTitle: "A somewhat longer first track" };
            }],
            [50, () => {
                check(coversLeft(resting().leftSectionWidth), "a title: the cover area as wide as the drawn section");
                check(leftOfClock() < resting().widestLeftSectionWidth - 0.5, "a title: the cover area narrower than at its widest");
                test.areaLeft = leftOfClock();
                media().activePlayer = { trackTitle: "Song" };
            }],
            [50, () => {
                check(resting().musicText === "Song", "the next track: its title drawn");
                check(coversLeft(resting().leftSectionWidth), "the next track: the cover area as wide as its drawn title");
                check(leftOfClock() < test.areaLeft - 0.5, "the next track, a shorter title: a narrower cover area");
                test.areaLeft = leftOfClock();
                // Lyric lines of this track from here on.
                resting().musicText = "A somewhat longer lyric line";
            }],
            [50, () => {
                check(coversLeft(resting().leftSectionWidth), "a longer line: the cover area as wide as the drawn section");
                check(leftOfClock() > test.areaLeft + 0.5, "a longer line: a wider cover area");
                test.areaLeft = leftOfClock();
                test.widestLine = leftOfClock();
                resting().musicText = "Song";
            }],
            [50, () => {
                check(resting().leftSectionWidth < test.areaLeft - 0.5, "the short line again: drawn narrower");
                check(coversLeft(test.areaLeft), "the short line again, same track: the cover area stays as wide as for the longer line");
            }],
        ].concat(lyricLines.map(line => [50, () => { checkLine(); resting().musicText = line; }]), [
            [50, () => {
                checkLine();
                watch().container.restingMusicVisible = false;
            }],
            [50, () => {
                check(coversLeft(0), "music gone: the cover area starts at the clock again");
                watch().container.restingMusicVisible = true;
                check(leftOfClock() > resting().leftSectionWidth - 0.5, "music back: at once the cover area at least as wide as the drawn line");
            }],
            [50, () => {
                check(coversLeft(resting().leftSectionWidth), "music back: the cover area as wide as the drawn line");
                check(leftOfClock() < test.areaLeft - 0.5, "music back: the cover area narrower than before the music went");
                resting().musicText = "A somewhat longer lyric line";
            }],
            [50, () => {
                test.areaLeft = leftOfClock();
                resting().musicText = "";
            }],
            [50, () => {
                check(coversLeft(resting().leftSectionWidth), "no line, nothing playing: the cover area as wide as the cover and bars drawn");
                media().activePlayer = playing("Song");
            }],
            [50, () => {
                check(coversLeft(resting().widestLeftSectionWidth), "no line yet, a player plays: the cover area at its widest");
                resting().musicText = "Song";
            }],
            [50, () => {
                check(coversLeft(resting().leftSectionWidth), "a short line after none: the cover area as wide as the drawn line");
                check(leftOfClock() < test.areaLeft - 0.5, "a short line after none: the cover area narrower than for the longer line before");
                resting().musicText = "An even longer lyric line than that one";
            }],
            [50, () => {
                test.areaLeft = leftOfClock();
                // The next track while the last line of this one is still drawn.
                media().activePlayer = playing("Hi");
            }],
            [50, () => {
                check(coversLeft(test.areaLeft), "the next track, the line before still drawn: the cover area as wide as that line");
                resting().musicText = "Hi";
            }],
            [50, () => {
                check(coversLeft(resting().leftSectionWidth), "the next track's title: the cover area as wide as it, not as the last line of the track before");
                check(leftOfClock() < test.areaLeft - 0.5, "the next track's title: the cover area narrower than for the last line before");
            }],
        ]),
        "no-source": [
            [300, () => {
                check(shown() && zoneAtStart > 0 && zoneAtStart === island.baseExclusiveZone, "no source: shown with reserved space");
                cover(true);
            }],
            [400, () => check(shown() && island.exclusiveZoneTargetActive && island.autoHideRevealHeight === 0,
                "no source: covering changes nothing")],
        ].concat(panelsWhileHidden),
        "always": [
            [300, () => {
                check(!watch().active, "always: no cover watch");
                check(!shown(), "always: hidden at start");
                watch().container.restingMusicVisible = true;
            }],
            [100, () => {
                check(shown(), "always: music keeps the island with keep-activities");
                watch().container.restingMusicVisible = false;
            }],
            [500, () => { check(!shown(), "always: hides after the music"); island.hideIslandWindow(); }],
            [50, () => {
                check(!shown(), "always: hidden by IPC");
                config.setText('{"islandAutoHideEnabled":false}');
                UserConfig.reload();
            }],
            [50, () => check(shown(), "a change of the mode forgets the hide by IPC")],
        ],
        "always-disabled": [
            // As `flotsam island disableAutoHide`.
            [300, () => island.shellRootController = { islandAutoHideRuntimeEnabled: false }],
            [50, () => check(shown(), "always, disabled by IPC: shown")],
        ].concat(panelsWhileHidden),
        "never": [
            [300, () => {
                check(!watch().active, "never: no cover watch");
                check(shown() && zoneAtStart > 0, "never: shown with reserved space");
            }],
        ].concat(panelsWhileHidden),
    })

    FileView {
        id: config
        path: UserConfig.userConfigPath
        blockWrites: true
    }

    DynamicIslandWindow {
        id: island
        // Unmapped, so its width stays what it is before Quickshell makes a window.
        screen: Quickshell.screens[0]
        visible: false
        Component.onCompleted: {
            test.zoneAtStart = exclusiveZone;
            test.progressAtStart = autoHideProgress;
        }
        onAutoHideProgressChanged: test.progressChanges++
    }

    Timer {
        running: true
        interval: test.scenarios[test.scenario][0][0]
        onTriggered: {
            const steps = test.scenarios[test.scenario];
            steps[test.step][1]();
            if (test.failed)
                return;
            test.step++;
            if (test.step === steps.length) {
                console.info("AUTOHIDE_TEST_PASS " + test.scenario + " " + test.checks);
                Qt.quit();
                return;
            }
            interval = steps[test.step][0];
            restart();
        }
    }
}
