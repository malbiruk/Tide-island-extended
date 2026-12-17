import QtQuick
import FlotsamSettings 1.0

SectionCard {
    id: section

    // As the island reads it: "none" is disabled too, anything unknown is auto.
    readonly property string driver: {
        const driver = UserConfig.powerProfileDriver.trim().toLowerCase()
        return driver === "none" ? "disabled"
            : ["powerprofilesctl", "tlp", "disabled"].includes(driver) ? driver : "auto"
    }
    readonly property bool usesTlp: driver === "tlp" || driver === "auto" && !backend.hasPowerProfiles

    title: "Power Profiles"

    ChoiceRow {
        title: "Backend"
        help: {
            if (section.driver === "powerprofilesctl")
                return backend.hasPowerProfiles
                    ? "Using power-profiles-daemon or tuned-ppd (no password required)"
                    : "Neither power-profiles-daemon nor tuned-ppd was found"
            if (section.driver === "tlp")
                return "Use TLP power management daemon (asks for your password)"
            if (section.driver === "disabled")
                return "Hide power profile controls from the Control Center"
            return backend.hasPowerProfiles
                ? "Automatic: using power-profiles-daemon or tuned-ppd (no root password needed)"
                : backend.hasTlp()
                    ? "Automatic: using TLP (asks for your password)"
                    : "Automatic: no supported power service found"
        }
        keyName: "powerProfileDriver"
        selected: section.driver
        options: [
            { label: "Auto", value: "auto" },
            { label: "PPD / tuned-ppd", value: "powerprofilesctl" },
            { label: "TLP", value: "tlp" },
            { label: "Disabled", value: "disabled" }
        ]
    }

    Rectangle {
        width: parent.width
        height: 1
        visible: section.usesTlp
        color: Theme.splitLineColor
    }

    ChoiceRow {
        title: "TLP Permission"
        visible: section.usesTlp
        help: selected === "skip" ? "Hide TLP power profile controls"
                                  : "Ask through the system authentication dialog"
        keyName: "tlpPermissionMode"
        selected: UserConfig.tlpPermissionMode.trim() === "skip" ? "skip" : "ask"
        options: [
            { label: "Disabled", value: "skip" },
            { label: "Ask", value: "ask" }
        ]
    }
}
