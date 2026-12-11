import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Controls.ScrollView {
    id: page
    contentWidth: availableWidth
    clip: true

    FileDialog {
        id: exportDialog
        title: "导出 Plasma WinPointer 诊断"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["JSON 文件 (*.json)"]
        onAccepted: controller.exportDiagnostics(selectedFile)
    }

    ColumnLayout {
        width: page.availableWidth
        spacing: 18

        Item { implicitHeight: 2 }

        // Health & Compatibility
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            spacing: 10

            Kirigami.Heading {
                level: 4
                text: "健康与兼容性"
            }

            Kirigami.FormLayout {
                Layout.fillWidth: true

                Controls.Label {
                    Kirigami.FormData.label: "运行模块兼容:"
                    text: controller.statusFacts.running_compatible || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "下次启动兼容:"
                    text: controller.statusFacts.startup_compatible || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "需要重新编译:"
                    text: controller.statusFacts.repair_required || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "需要重新登录:"
                    text: controller.statusFacts.relogin_required || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "已安装 KWin:"
                    text: controller.statusFacts.installed_kwin_version || "—"
                }
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
        }

        // Input Diagnostics
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            spacing: 10

            Kirigami.Heading {
                level: 4
                text: "输入诊断"
            }

            Kirigami.FormLayout {
                Layout.fillWidth: true

                Controls.Label {
                    Kirigami.FormData.label: "已处理报告:"
                    text: controller.diagnosticFacts.processed || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "透传报告:"
                    text: controller.diagnosticFacts.passthrough || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "输入批次:"
                    text: controller.diagnosticFacts.batches || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "最近样本距今:"
                    text: controller.diagnosticFacts.last_age_ms || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "样本设备:"
                    text: controller.diagnosticFacts.device || "—"
                    font.family: "monospace"
                }
                Controls.Label {
                    Kirigami.FormData.label: "原始位移:"
                    text: controller.diagnosticFacts.raw || "—"
                    font.family: "monospace"
                }
                Controls.Label {
                    Kirigami.FormData.label: "处理后位移:"
                    text: controller.diagnosticFacts.output || "—"
                    font.family: "monospace"
                }
                Controls.Label {
                    Kirigami.FormData.label: "屏幕缩放 / 有效 DPI:"
                    text: controller.diagnosticFacts.display || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "实际 trace 状态:"
                    text: controller.diagnosticFacts.trace_enabled || "—"
                }
                Controls.Label {
                    Kirigami.FormData.label: "trace 样本 / 容量:"
                    text: controller.diagnosticFacts.trace_samples || "—"
                }
            }

            Kirigami.InlineMessage {
                Layout.fillWidth: true
                visible: controller.diagnosticsError.length > 0
                type: Kirigami.MessageType.Error
                text: controller.diagnosticsError
            }

            Controls.CheckBox {
                objectName: "traceCheckBox"
                text: "记录逐报告 trace（待应用设置）"
                checked: controller.draftTrace
                enabled: controller.canEdit
                onToggled: controller.setTrace(checked)
            }

            Controls.Label {
                Layout.fillWidth: true
                text: "trace 仅保存在 KWin 模块内存中，最多 4096 份；关闭记录后清空。关闭面板不会自动关闭记录。"
                color: Kirigami.Theme.disabledTextColor
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                wrapMode: Text.WordWrap
            }

            RowLayout {
                spacing: 8

                Controls.Button {
                    objectName: "exportButton"
                    text: "导出诊断 JSON…"
                    icon.name: "document-save-as"
                    enabled: !controller.busy
                    onClicked: exportDialog.open()
                }

                Controls.Button {
                    objectName: "resetButton"
                    text: "重置算法状态"
                    icon.name: "edit-reset"
                    enabled: controller.canReset
                    onClicked: controller.resetState()
                }
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
        }

        // Terminal Maintenance
        ColumnLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 20
            spacing: 10

            Kirigami.Heading {
                level: 4
                text: "终端维护"
            }

            Controls.TextArea {
                Layout.fillWidth: true
                readOnly: true
                selectByMouse: true
                font.family: "monospace"
                text: "plasma-winpointer-ctl doctor\nplasma-winpointer-ctl status\nplasma-winpointer-ctl raw-probe wayland"
            }

            RowLayout {
                spacing: 8

                Controls.Button {
                    text: "复制诊断命令"
                    icon.name: "edit-copy"
                    onClicked: controller.copyText("plasma-winpointer-ctl doctor")
                }

                Controls.Button {
                    text: "复制探针命令"
                    icon.name: "edit-copy"
                    onClicked: controller.copyText("plasma-winpointer-ctl raw-probe wayland")
                }
            }

            Controls.Label {
                Layout.fillWidth: true
                text: "若系统升级 KWin 导致不兼容，请从源码目录重新运行 ./scripts/build-deb.sh 并安装新生成的 .deb 包。"
                color: Kirigami.Theme.disabledTextColor
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                wrapMode: Text.WordWrap
            }
        }

        Item { implicitHeight: 16 }
    }
}
