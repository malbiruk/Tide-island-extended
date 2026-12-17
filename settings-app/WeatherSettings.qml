import QtQuick
import FlotsamSettings 1.0

SectionCard {
    title: "Weather"

    SwitchRow {
        title: "Enable Weather"
        help: "Gets the weather from wttr.in at start, at each refresh interval, when you change the town or units, when you refresh, and when you open it with no data yet. wttr.in sees your IP address and the town you set."
        keyName: "weatherEnabled"
    }

    SplitLine {}

    TextRow {
        title: "Location"
        help: "City or region name. Without one, wttr.in finds your location from your IP address"
        keyName: "weatherLocation"
        placeholder: "Auto-detect (IP location)"
    }

    SplitLine {}

    ChoiceRow {
        title: "Temperature Units"
        help: "Choose Celsius (°C, km/h) or Fahrenheit (°F, mph)"
        keyName: "weatherUnits"
        selected: UserConfig.weatherUnits === "imperial" ? "imperial" : "metric"
        options: [
            { label: "Metric (°C)", value: "metric" },
            { label: "Imperial (°F)", value: "imperial" }
        ]
    }

    SplitLine {}

    ChoiceRow {
        title: "Refresh Interval"
        help: "How often to check for weather updates from wttr.in"
        keyName: "weatherRefreshInterval"
        options: [
            { label: "15 min", value: 900000 },
            { label: "30 min", value: 1800000 },
            { label: "1 hour", value: 3600000 },
            { label: "2 hours", value: 7200000 }
        ]
    }

    component SplitLine: Rectangle {
        width: parent.width
        height: 1
        color: Theme.splitLineColor
    }
}
