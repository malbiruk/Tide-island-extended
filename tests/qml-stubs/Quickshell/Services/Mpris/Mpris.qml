pragma Singleton
import QtQml

// Stands in for Quickshell's Mpris: one player, playing a track.
QtObject {
    readonly property QtObject player: QtObject {
        readonly property int playbackState: MprisPlaybackState.Playing
        readonly property string trackTitle: "Song"
        readonly property string dbusName: "org.mpris.MediaPlayer2.test"
    }
    readonly property var players: ({ values: [player] })
}
