import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Controls.ScrollView {
    id: page
    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: page.availableWidth
        spacing: 18

        Item { implicitHeight: 2 }

        // Pointer Settings Section
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            spacing: 10

            Kirigami.Heading {
                level: 4
                text: "指针设置"
            }

            Kirigami.FormLayout {
                Layout.fillWidth: true

                Controls.CheckBox {
                    objectName: "enabledSwitch"
                    Kirigami.FormData.label: "总开关:"
                    text: "启用 Plasma WinPointer"
                    checked: controller.draftEnabled
                    enabled: controller.canEdit
                    onToggled: controller.setEnabled(checked)
                }

                RowLayout {
                    Kirigami.FormData.label: "指针速度:"
                    Layout.fillWidth: true
                    spacing: 10
                    enabled: controller.canEdit

                    Controls.Label {
                        text: "慢"
                        color: Kirigami.Theme.disabledTextColor
                    }

                    Controls.Slider {
                        objectName: "speedSlider"
                        Layout.fillWidth: true
                        from: 1
                        to: 20
                        stepSize: 1
                        snapMode: Controls.Slider.SnapAlways
                        value: controller.draftPointerSpeed
                        onMoved: controller.setPointerSpeed(Math.round(value))
                    }

                    Controls.Label {
                        text: "快"
                        color: Kirigami.Theme.disabledTextColor
                    }

                    Controls.SpinBox {
                        objectName: "speedSpinBox"
                        from: 1
                        to: 20
                        value: controller.draftPointerSpeed
                        editable: true
                        implicitWidth: 96
                        textFromValue: function(value) { return value + " / 20" }
                        valueFromText: function(text) {
                            var n = parseInt(text, 10)
                            return isNaN(n) ? controller.draftPointerSpeed : Math.max(1, Math.min(20, n))
                        }
                        onValueModified: controller.setPointerSpeed(value)
                    }
                }

                Controls.CheckBox {
                    objectName: "eppCheckBox"
                    Kirigami.FormData.label: "加速度:"
                    text: "提高指针精确度（Windows 11 EPP）"
                    checked: controller.draftEpp
                    enabled: controller.canEdit
                    onToggled: controller.setEpp(checked)
                }
            }

            Controls.Label {
                Layout.fillWidth: true
                text: "更改会保留为草稿。点击底部「应用」后统一保存，并清除 CLI 的临时启停覆盖。游戏原始输入（Raw Input）在 Wayland 与 XWayland 下均原样保留。"
                color: Kirigami.Theme.disabledTextColor
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                wrapMode: Text.WordWrap
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
        }

        // Runtime Status Section
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            spacing: 10

            Kirigami.Heading {
                level: 4
                text: "当前运行状态"
            }

            Kirigami.FormLayout {
                Layout.fillWidth: true

                Controls.Label {
                    Kirigami.FormData.label: "运行状态:"
                    text: controller.statusFacts.state || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "保存的启用设置:"
                    text: controller.statusFacts.configured_enabled || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "模块已加载:"
                    text: controller.statusFacts.loaded || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "实际生效:"
                    text: controller.statusFacts.active || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "CLI 临时覆盖:"
                    text: controller.statusFacts.temporary_override || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "健康状态:"
                    text: controller.statusFacts.healthy || "—"
                    color: controller.healthy ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.negativeTextColor
                }
                Controls.Label {
                    Kirigami.FormData.label: "下次启动:"
                    text: controller.statusFacts.startup_state || "—"
                }
            }

            Controls.Label {
                Layout.fillWidth: true
                text: "关闭面板后，KWin 模块与会话检查服务继续在后台运行。"
                color: Kirigami.Theme.disabledTextColor
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                wrapMode: Text.WordWrap
            }
        }

        Item { implicitHeight: 16 }
    }
}
