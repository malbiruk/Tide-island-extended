pragma Singleton
import QtQuick
import FlotsamSettings 1.0

// Writes userconfig.json. UserConfig, the island's own reader of it, gives the values in use.
QtObject {
    readonly property string errorString: backend.errorString
    // Edits not yet written; save() sends only these keys, so values changed
    // outside the app (e.g. doNotDisturb from the island) are left alone.
    property var pendingChanges: ({})
    property var pendingRemovals: ({})

    // A change that couldn't be saved waits for Retry, no longer than the banner that has it.
    onErrorStringChanged: {
        if (errorString === "") {
            pendingChanges = {};
            pendingRemovals = {};
        }
    }

    // A text as the file has it, where UserConfig has what became of it (a split command, a found picture).
    function text(key) {
        const value = backend.userConfig[key];
        return typeof value === "string" ? value : "";
    }

    function setValue(key, value) {
        pendingChanges[key] = value;
        delete pendingRemovals[key];
    }

    function remove(key) {
        delete pendingChanges[key];
        pendingRemovals[key] = true;
    }

    function save() {
        if (!backend.save(pendingChanges, Object.keys(pendingRemovals)))
            return false;
        pendingChanges = {};
        pendingRemovals = {};
        UserConfig.reload();
        return true;
    }

    function write(key, value) {
        setValue(key, value);
        save();
    }

    // An emptied text goes back to the default.
    function writeText(key, text) {
        if (text.trim() === "")
            remove(key);
        else
            setValue(key, text.trim());
        save();
    }
}
