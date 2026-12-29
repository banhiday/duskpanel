import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    title: "Dusk Panel"
    visible: true
    width: 650
    height: 720
    minimumWidth: 430
    minimumHeight: 470
    color: theme.background
    Material.theme: theme.light ? Material.Light : Material.Dark
    Material.accent: theme.accent
    Material.foreground: theme.foreground
    Material.background: theme.background
    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft
    readonly property bool previewing: backend.seconds > 0
    readonly property bool editable: !backend.busy && !previewing && ![1,2,5,6].includes(backend.error)
    readonly property color muted: Qt.alpha(theme.foreground, 0.72)
    readonly property color line: Qt.alpha(theme.foreground, 0.14)
    readonly property var baseNames: [qsTr("Day"),qsTr("Reading"),qsTr("Evening"),qsTr("Gaming")]
    readonly property var allNames: baseNames.concat(Array.from(backend.prefs.names))
    onClosing: function(event) {
        if (backend.prefs.options.automatic) {
            event.accepted = false
            if (backend.busy) return
            if (previewing) backend.revert()
            manager.close()
            help.close()
            win.hide()
        }
    }
    property int profile: -1
    function syncValues() {
        panel.value = backend.brightness
        dim.value = backend.dimming
        heat.value = backend.temperature
        profile = -1
    }
    function select(i: int) {
        if (!editable) return
        const v = backend.prefs.values(i)
        if (v.length !== 3) return
        panel.value = v[0]
        dim.value = v[1]
        heat.value = v[2]
        profile = i
    }
    function tryValues() {
        if (editable) backend.preview(panel.value,dim.value,heat.value)
    }
    Connections {
        target: backend
        function onQuickReady(index: int) {
            manager.close()
            help.close()
            win.select(index)
            win.tryValues()
        }
        function onSync() { win.syncValues() }
    }
    Component.onCompleted: syncValues()
    Shortcut { enabled: !manager.visible; sequence: "?"; onActivated: help.opened ? help.close() : help.open() }
    Shortcut { enabled: !manager.visible; sequence: "Q"; onActivated: win.close() }
    Shortcut { sequence: "Space"; enabled: !manager.visible && win.editable && !help.visible; onActivated: win.tryValues() }
    Shortcut { sequence: "Escape"; enabled: !manager.visible && win.previewing && !help.visible; onActivated: backend.revert() }
    Shortcut { sequence: "Return"; enabled: !manager.visible && win.previewing && !help.visible; onActivated: backend.keep() }
    Shortcut { sequence: "1"; enabled: !manager.visible && !help.visible; onActivated: win.select(0) }
    Shortcut { sequence: "2"; enabled: !manager.visible && !help.visible; onActivated: win.select(1) }
    Shortcut { sequence: "3"; enabled: !manager.visible && !help.visible; onActivated: win.select(2) }
    Shortcut { sequence: "4"; enabled: !manager.visible && !help.visible; onActivated: win.select(3) }
    Shortcut { sequence: "P"; enabled: !manager.visible && !help.visible && win.editable; onActivated: manager.openPage(false) }
    Shortcut { sequence: "S"; enabled: !manager.visible && !help.visible && !backend.busy && !win.previewing; onActivated: manager.openPage(true) }
    component Action: Button {
        id: action
        property bool primary: false
        Material.roundedScale: theme.radius
        topInset: 0
        bottomInset: 0
        implicitHeight: 40
        implicitWidth: Math.max(42, implicitContentWidth + 26)
        padding: 6
        font.bold: true
        background: Rectangle {
            radius: theme.radius
            color: action.primary ? theme.accent : Qt.alpha(theme.foreground, action.hovered ? 0.13 : 0.055)
            border.width: action.visualFocus ? 2 : 1
            border.color: action.visualFocus ? theme.foreground : win.line
            opacity: action.down ? 0.65 : 1
        }
        contentItem: Label {
            text: action.text
            color: action.primary ? theme.accentForeground : theme.foreground
            font: action.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
        opacity: enabled ? 1 : 0.5
    }
    component Adjust: ColumnLayout {
        id: row
        required property string caption
        required property string unit
        property alias value: control.value
        property alias low: control.from
        property alias high: control.to
        property alias step: control.stepSize
        Layout.fillWidth: true
        spacing: 0
        RowLayout {
            Label { text: row.caption; font.pixelSize: 16; font.weight: Font.DemiBold; Layout.fillWidth: true }
            Label {
                text: Math.round(control.value) + row.unit
                color: theme.accent
                font.pixelSize: 17
                font.bold: true
            }
        }
        Slider {
            id: control
            Layout.fillWidth: true
            Layout.preferredHeight: 38
            leftPadding: 0
            rightPadding: 0
            enabled: win.editable
            Accessible.name: row.caption
            stepSize: 1
            snapMode: Slider.SnapAlways
            onMoved: win.profile = -1
            background: Rectangle {
                x: control.leftPadding
                y: (control.height - height) / 2
                width: control.availableWidth
                height: 7
                radius: Math.min(4,theme.radius)
                color: win.line
                Rectangle {
                    width: control.visualPosition * parent.width
                    height: parent.height
                    color: theme.accent
                    radius: parent.radius
                }
            }
            handle: Rectangle {
                width: 18; height: 18; radius: 9
                color: theme.background
                border.width: 4
                border.color: control.visualFocus || control.pressed ? theme.foreground : theme.accent
                x: control.visualPosition * (control.availableWidth - width)
                y: (control.height - height) / 2
            }
        }
    }
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: win.rightToLeft
        LayoutMirroring.childrenInherit: true
        ColumnLayout {
            anchors.centerIn: parent
            width: Math.min(parent.width - 44,680)
            height: Math.min(parent.height - 36,684)
            spacing: 14
            RowLayout {
                Image { source: "qrc:/duskpanel.svg"; sourceSize.width: 36; sourceSize.height: 36 }
                Label { text: "Dusk Panel"; font.bold: true; font.pixelSize: 25; Layout.fillWidth: true; leftPadding: 6 }
                Action { text: qsTr("Refresh"); enabled: !backend.busy && !win.previewing; onClicked: backend.refresh() }
                Action { text: "?"; Accessible.name: qsTr("Shortcuts"); onClicked: help.open() }
            }
            ScrollView {
                id: scroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: availableWidth
                clip: true
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                ColumnLayout {
                    width: scroll.availableWidth
                    spacing: 15
                    Rectangle {
                        id: sky
                        Layout.fillWidth: true
                        Layout.preferredHeight: 116
                        radius: theme.radius
                        clip: true
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0; color: "#1d1b3d" }
                            GradientStop { position: 0.55; color: "#534476" }
                            GradientStop { position: 1; color: Qt.tint("#f19786",Qt.rgba(1,0.58,0.09,(6500-heat.value)/5000)) }
                        }
                        Rectangle {
                            width: 74; height: 74; radius: 37
                            x: parent.width * 0.78 - 37
                            y: 7 + dim.value * 0.54
                            color: Qt.tint("#fff9db",Qt.rgba(1,0.47,0.1,(6500-heat.value)/5000))
                        }
                        Repeater {
                            model: 13
                            Rectangle {
                                required property int index
                                x: (index*79 + 37) % Math.floor(sky.width)
                                y: (index*19 + 10) % 70
                                width: index%3 === 0 ? 3 : 1; height: width; radius: width/2
                                color: "#fff1bd"; opacity: 0.58
                            }
                        }
                        Rectangle {
                            y: 79; width: parent.width; height: 37
                            color: "#332c57"
                            Repeater {
                                model: 5
                                Rectangle {
                                    required property int index
                                    width: 92 - index*15; height: 2; y: 3 + 6*index
                                    x: sky.width * 0.78 - width/2 + Math.sin(index*3.6)*8
                                    color: "#ffba90"; opacity: 0.9-index*0.15
                                }
                            }
                        }
                        Column {
                            x: 20; y: 22; spacing: 4
                            Label { text: qsTr("CURRENT SETTINGS"); font.letterSpacing: 1.5; font.pixelSize: 11; color: "#e5ddff" }
                            Label {
                                color: "#ffffff"; font.bold: true; font.pixelSize: sky.width < 500 ? 16 : 21
                                text: backend.busy ? "…" : [1,2,5,6].includes(backend.error) ? "—" :
                                      qsTr("%1%  ·  %2%  ·  %3 K").arg(backend.brightness).arg(backend.dimming).arg(backend.temperature)
                            }
                        }
                    }
                    RowLayout {
                        spacing: 6
                        Repeater {
                            model: win.baseNames
                            Action {
                                required property int index
                                required property string modelData
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                text: modelData
                                font.pixelSize: 14
                                primary: win.profile === index
                                enabled: win.editable
                                onClicked: win.select(index)
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        ComboBox {
                            id: picker
                            Layout.fillWidth: true
                            Layout.preferredWidth: 145
                            Layout.minimumWidth: 82
                            Material.roundedScale: theme.radius
                            enabled: !backend.busy && !win.previewing && count > 1
                            model: Array.from(backend.outputs).map(n => n || qsTr("Built-in display"))
                            currentIndex: backend.outputs.indexOf(backend.output)
                            onActivated: index => backend.selectOutput(backend.outputs[index])
                        }
                        Action { text: qsTr("My profiles"); enabled: win.editable; onClicked: manager.openPage(false) }
                        Action {
                            text: qsTr("Schedule")
                            primary: !!backend.prefs.options.automatic
                            enabled: !backend.busy && !win.previewing
                            onClicked: manager.openPage(true)
                        }
                    }
                    Adjust { id: panel; caption: qsTr("Panel brightness"); unit: "%"; low: 1; high: 100 }
                    Adjust { id: dim; caption: qsTr("Software dimming"); unit: "%"; low: 0; high: 65 }
                    Adjust { id: heat; caption: qsTr("Color temperature"); unit: " K"; low: 2500; high: 6500; step: 100 }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        color: win.muted
                        text: qsTr("Dimming and color affect all displays. Software dimming does not guarantee flicker-free operation.")
                    }
                }
            }
            Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: win.line }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                visible: backend.error > 0 || backend.prefs.failed
                text: backend.prefs.failed ? qsTr("Cannot write the settings file.") : ["",qsTr("Cannot read the panel. Check brightnessctl and permissions."),
                       qsTr("Cannot read Hyprsunset. Check its connection and refresh."),
                       qsTr("The display changed elsewhere. Review the new values."),
                       qsTr("Could not apply. Previous settings restored. Check Hyprsunset and brightnessctl."),
                       qsTr("Restore failed. Check your brightness keys and Hyprsunset, then refresh."),
                       qsTr("Monitor unavailable. Check DDC/CI, the connection and permissions.")][backend.error]
            }
            RowLayout {
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    color: win.previewing ? theme.accent : win.muted
                    text: win.previewing ? qsTr("Reverting in %1 s").arg(backend.seconds) : qsTr("15-second preview")
                }
                Action {
                    text: win.previewing ? qsTr("Revert") : qsTr("Reset")
                    enabled: win.previewing || win.editable
                    onClicked: win.previewing ? backend.revert() : win.syncValues()
                }
                Action {
                    objectName: "preview"
                    text: win.previewing ? qsTr("Keep") : qsTr("Preview")
                    primary: true
                    enabled: win.previewing || win.editable
                    onClicked: win.previewing ? backend.keep() : win.tryValues()
                }
            }
        }
    }
    Popup {
        id: manager
        objectName: "manager"
        anchors.centerIn: Overlay.overlay
        width: Math.min(win.width - 26, 510)
        height: Math.min(win.height - 30, scheduling ? 505 : 420)
        modal: true
        focus: true
        padding: 20
        background: Rectangle { color: theme.background; radius: theme.radius; border.color: win.line }
        property bool scheduling: false
        property string feedback: ""
        function openPage(schedule: bool) {
            (settingsScroll.contentItem as Flickable).contentY = 0
            scheduling = schedule
            feedback = ""
            const o = backend.prefs.options
            restore.checked = o.restore ?? true
            autoMode.checked = o.automatic ?? false
            morning.text = o.morning ?? "07:00"
            evening.text = o.evening ?? "20:00"
            dayProfile.currentIndex = o.dayName ? 4 + backend.prefs.names.indexOf(o.dayName) : o.day ?? 0
            nightProfile.currentIndex = o.nightName ? 4 + backend.prefs.names.indexOf(o.nightName) : o.night ?? 2
            nameField.clear()
            custom.currentIndex = backend.prefs.names.length ? 0 : -1
            open()
        }
        component Choice: ComboBox {
            Layout.fillWidth: true
            Material.roundedScale: theme.radius
            model: win.allNames
        }
        component Hour: TextField {
            Layout.preferredWidth: 94
            inputMask: "99:99"
            horizontalAlignment: TextInput.AlignHCenter
            Material.roundedScale: theme.radius
        }
        ColumnLayout {
            anchors.fill: parent
            spacing: 10
            RowLayout {
                Label {
                    Layout.fillWidth: true
                    font.pixelSize: 21
                    font.bold: true
                    text: manager.scheduling ? qsTr("Schedule") : qsTr("My profiles")
                }
                Action { text: "×"; Accessible.name: qsTr("Close"); onClicked: manager.close() }
            }
            ScrollView {
                id: settingsScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth
                ColumnLayout {
                    width: settingsScroll.availableWidth
                    spacing: 10
                    ColumnLayout {
                        visible: !manager.scheduling
                        Layout.fillWidth: true
                        spacing: 12
                        Label { text: qsTr("Save slider values"); font.bold: true }
                        Label {
                            color: theme.accent
                            text: qsTr("%1%  ·  %2%  ·  %3 K").arg(panel.value).arg(dim.value).arg(heat.value)
                        }
                        RowLayout {
                            TextField {
                                id: nameField
                                objectName: "profileName"
                                Layout.fillWidth: true
                                maximumLength: 32
                                placeholderText: qsTr("Profile name")
                                Material.roundedScale: theme.radius
                            }
                            Action {
                                objectName: "saveProfile"
                                primary: true
                                text: backend.prefs.names.indexOf(nameField.text.trim()) >= 0 ? qsTr("Replace") : qsTr("Save")
                                enabled: nameField.text.trim().length > 0
                                onClicked: {
                                    if (backend.prefs.store(nameField.text,panel.value,dim.value,heat.value)) {
                                        custom.currentIndex = backend.prefs.names.indexOf(nameField.text.trim())
                                        manager.feedback = qsTr("Saved")
                                        nameField.clear()
                                    } else manager.feedback = qsTr("Cannot save. Check the name and the 32-profile limit.")
                                }
                            }
                        }
                        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: win.line }
                        Label { text: qsTr("Saved profiles"); font.bold: true }
                        Label {
                            text: qsTr("No saved profiles yet.")
                            visible: !backend.prefs.names.length
                        }
                        Choice { id: custom; model: backend.prefs.names; visible: count > 0 }
                        RowLayout {
                            visible: custom.count > 0
                            Action {
                                text: qsTr("Delete")
                                onClicked: confirmDelete.open()
                            }
                            Item { Layout.fillWidth: true }
                            Action {
                                text: qsTr("Load sliders")
                                onClicked: { win.select(custom.currentIndex+4); manager.close() }
                            }
                        }
                    }
                    ColumnLayout {
                        visible: manager.scheduling
                        Layout.fillWidth: true
                        Switch {
                            id: restore
                            text: qsTr("Restore kept settings at login")
                            font.pixelSize: win.width < 475 ? 12 : 14
                            enabled: !autoMode.checked
                        }
                        Switch {
                            id: autoMode
                            text: qsTr("Automatic switching")
                        }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            color: win.muted
                            text: qsTr("The schedule takes priority at login and on wake. Changes start at the next transition. Target: %1").arg(backend.output || qsTr("Built-in display"))
                        }
                        Label { text: qsTr("Day starts"); font.bold: true }
                        RowLayout {
                            enabled: autoMode.checked
                            Hour { id: morning }
                            Choice { id: dayProfile }
                        }
                        Label { text: qsTr("Evening starts"); font.bold: true }
                        RowLayout {
                            enabled: autoMode.checked
                            Hour { id: evening }
                            Choice { id: nightProfile }
                        }
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                visible: text.length > 0
                text: backend.prefs.failed ? qsTr("Cannot write the settings file.") : manager.feedback
            }
            Action {
                Layout.fillWidth: true
                visible: manager.scheduling
                primary: true
                text: qsTr("Save settings")
                onClicked: {
                    if (backend.prefs.configure(restore.checked,autoMode.checked,morning.text,evening.text,
                                                dayProfile.currentIndex,nightProfile.currentIndex,backend.output))
                        manager.close()
                    else manager.feedback = qsTr("Use two different times in HH:mm format.")
                }
            }
        }
        Popup {
            id: confirmDelete
            anchors.centerIn: Overlay.overlay
            modal: true
            focus: true
            padding: 18
            background: Rectangle { color: theme.background; border.color: win.line; radius: theme.radius }
            ColumnLayout {
                Label { text: qsTr("Delete this profile?"); font.bold: true }
                Label { text: qsTr("Schedules will fall back to defaults."); font.pixelSize: 13 }
                RowLayout {
                    Action { text: qsTr("Cancel"); onClicked: confirmDelete.close() }
                    Action { text: qsTr("Delete"); onClicked: {
                        backend.prefs.remove(custom.currentIndex+4)
                        confirmDelete.close()
                        manager.feedback = ""
                    } }
                }
            }
        }
    }
    Popup {
        id: help
        objectName: "help"
        anchors.centerIn: Overlay.overlay
        modal: true
        focus: true
        padding: 24
        background: Rectangle {
            color: theme.background
            border.color: theme.colors.selection
            radius: theme.radius
        }

        ColumnLayout {
            spacing: 8
            // A popup is not an Item and doesn't inherit the window's
            // mirroring, so its content opts in.
            LayoutMirroring.enabled: win.rightToLeft
            LayoutMirroring.childrenInherit: true

            Repeater {
                model: [
                    { keys: "P", action: qsTr("My profiles") },
                    { keys: "S", action: qsTr("Schedule") },
                    { keys: "1–4", action: qsTr("Select profile") },
                    { keys: "Space", action: qsTr("Preview") },
                    { keys: "Enter", action: qsTr("Keep") },
                    { keys: "Esc", action: qsTr("Revert") },
                    { keys: "?", action: qsTr("Show or hide the shortcuts") },
                    { keys: "Q", action: qsTr("Quit") }
                ]
                delegate: RowLayout {
                    required property var modelData
                    spacing: 24

                    Label {
                        Layout.preferredWidth: 64
                        text: modelData.keys
                        color: theme.accent
                        font.bold: true
                    }
                    Label { text: modelData.action }
                }
            }
        }
    }
}
