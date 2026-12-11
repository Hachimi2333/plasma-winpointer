import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

ColumnLayout {
    id: page
    spacing: 12

    Controls.Label {
        Layout.fillWidth: true
        Layout.topMargin: 16
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        text: "排除的设备使用系统原生处理（触摸板、数位板和虚拟设备自动透传）。更改需点击底部「应用」。"
        color: Kirigami.Theme.disabledTextColor
        wrapMode: Text.WordWrap
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        visible: controller.devicesError.length > 0
        type: Kirigami.MessageType.Error
        text: controller.devicesError
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.leftMargin: 20
        Layout.rightMargin: 20
        Layout.bottomMargin: 16
        radius: 4
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        Kirigami.Theme.inherit: false
        color: Kirigami.Theme.backgroundColor
        border.width: 1
        border.color: Qt.alpha(Kirigami.Theme.disabledTextColor, 0.35)
        clip: true

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            // Header row
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 32
                color: Kirigami.Theme.alternateBackgroundColor

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    spacing: 10

                    Controls.Label {
                        text: "设备名称"
                        font.bold: true
                        Layout.fillWidth: true
                    }
                    Controls.Label {
                        text: "状态"
                        font.bold: true
                        Layout.preferredWidth: 132
                    }
                    Controls.Label {
                        text: "排除"
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        Layout.preferredWidth: 48
                    }
                    Controls.Label {
                        text: "设备 ID"
                        font.bold: true
                        Layout.preferredWidth: 196
                    }
                }
            }

            Kirigami.Separator {
                Layout.fillWidth: true
            }

            ListView {
                objectName: "devicesListView"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: controller.deviceModel

                Controls.Label {
                    anchors.centerIn: parent
                    visible: controller.deviceCount === 0
                    text: "暂无可显示的设备。"
                    color: Kirigami.Theme.disabledTextColor
                }

                delegate: Rectangle {
                    required property int index
                    required property string deviceId
                    required property string name
                    required property string stateText
                    required property bool eligible
                    required property bool accelerated
                    required property bool excluded
                    required property bool editable

                    width: ListView.view.width
                    height: 36
                    color: (index % 2 === 1) ? Kirigami.Theme.alternateBackgroundColor : "transparent"

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 10

                        Controls.Label {
                            text: name
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        Controls.Label {
                            text: stateText
                            elide: Text.ElideRight
                            color: accelerated ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.disabledTextColor
                            Layout.preferredWidth: 132
                        }

                        Item {
                            Layout.preferredWidth: 48
                            Layout.fillHeight: true
                            Controls.CheckBox {
                                anchors.centerIn: parent
                                checked: excluded
                                enabled: editable
                                visible: eligible
                                onToggled: controller.setExcluded(deviceId, checked)
                            }
                            Controls.Label {
                                anchors.centerIn: parent
                                visible: !eligible
                                text: "—"
                                color: Kirigami.Theme.disabledTextColor
                            }
                        }

                        Controls.Label {
                            text: deviceId
                            font.family: "monospace"
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            color: Kirigami.Theme.disabledTextColor
                            elide: Text.ElideMiddle
                            Layout.preferredWidth: 196
                        }
                    }
                }
            }
        }
    }
}
