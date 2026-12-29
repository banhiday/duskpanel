import QtQuick
import qs.Commons
import qs.Commons as Commons
import qs.Ui

BarWidget {
    id: root
    moduleName: "duskpanel.quick"
    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight
    property bool popupOpen: false
    function close() { popupOpen = false }
    function launch(index) {
        const commands = ["duskpanel", "duskpanel --profile 1", "duskpanel --profile 2",
                          "duskpanel --profile 3", "duskpanel --profile 4"]
        close()
        root.bar.run(commands[index])
    }
    Translations { id: strings; directory: Qt.resolvedUrl("i18n") }
    WidgetButton {
        id: button
        anchors.fill: parent
        bar: root.bar
        text: "󰃠"
        tooltipText: strings.t("tip")
        onPressed: function(mouseButton) {
            if (mouseButton === Qt.RightButton) root.launch(0)
            else root.popupOpen = !root.popupOpen
        }
    }
    PopupCard {
        id: popup
        anchorItem: root
        owner: root
        bar: root.bar
        open: root.popupOpen
        contentWidth: popup.fittedContentWidth(Style.space(224))
        contentHeight: popup.fittedContentHeight(stack.implicitHeight)
        Column {
            id: stack
            width: parent.width
            spacing: Style.space(4)
            Repeater {
                model: [strings.t("open"),strings.t("day"),strings.t("read"),strings.t("night"),strings.t("game")]
                delegate: Rectangle {
                    required property int index
                    required property string modelData
                    width: stack.width
                    height: Style.space(32)
                    color: mouse.containsMouse ? Qt.alpha(Commons.Color.popups.text,0.12) : "transparent"
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        x: Style.space(8)
                        textFormat: Text.PlainText
                        text: modelData
                        font.family: Style.font.family
                        font.pixelSize: Style.font.body
                        font.bold: index === 0
                        color: Commons.Color.popups.text
                    }
                    MouseArea {
                        id: mouse
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: root.launch(parent.index)
                    }
                }
            }
        }
    }
}
