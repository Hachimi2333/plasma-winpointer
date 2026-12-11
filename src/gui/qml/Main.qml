import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import QtQuick.Window
import org.kde.kirigami as Kirigami

Controls.ApplicationWindow {
    id: root
    objectName: "mainWindow"

    title: "Plasma WinPointer" + (controller.dirty ? " *" : "")
    width: 860
    height: 640
    minimumWidth: 620
    minimumHeight: 500
    visible: true

    property bool closeAfterApply: false
    property bool discardClose: false

    function updatePolling() {
        controller.setPollingActive(root.visible && root.visibility !== Window.Minimized)
    }

    onVisibleChanged: updatePolling()
    onVisibilityChanged: updatePolling()
    Component.onCompleted: updatePolling()

    Connections {
        target: controller
        function onApplyFinished(saved, applied) {
            if (!root.closeAfterApply) {
                return
            }
            root.closeAfterApply = false
            if (saved && applied) {
                root.discardClose = true
                Qt.callLater(function() { root.close() })
            }
        }
    }

    onClosing: function(close) {
        if (!root.discardClose && controller.dirty) {
            close.accepted = false
            if (!controller.applying) {
                closeConfirmDialog.open()
            }
        }
    }

    Controls.Dialog {
        id: closeConfirmDialog
        objectName: "closeDialog"
        title: "有未保存的修改"
        modal: true
        anchors.centerIn: Overlay.overlay
        standardButtons: Controls.Dialog.NoButton

        ColumnLayout {
            spacing: Kirigami.Units.largeSpacing

            Controls.Label {
                text: "将修改应用后关闭，或放弃本次草稿。"
                wrapMode: Text.WordWrap
                Layout.maximumWidth: 380
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                Item { Layout.fillWidth: true }

                Controls.Button {
                    objectName: "cancelCloseButton"
                    text: "取消"
                    icon.name: "dialog-cancel"
                    onClicked: closeConfirmDialog.reject()
                }

                Controls.Button {
                    objectName: "discardCloseButton"
                    text: "放弃修改"
                    icon.name: "edit-delete"
                    onClicked: {
                        root.discardClose = true
                        closeConfirmDialog.reject()
                        root.close()
                    }
                }

                Controls.Button {
                    objectName: "applyCloseButton"
                    text: "应用并关闭"
                    icon.name: "dialog-ok-apply"
                    highlighted: true
                    enabled: controller.canApply
                    onClicked: {
                        root.closeAfterApply = true
                        closeConfirmDialog.accept()
                        controller.apply()
                    }
                }
            }
        }
    }

    component NavItem: Controls.ItemDelegate {
        id: navBtn
        property int targetPage: 0

        Layout.fillWidth: true
        implicitHeight: 36
        highlighted: controller.pageIndex === targetPage
        leftPadding: 10
        rightPadding: 10
        topPadding: 4
        bottomPadding: 4

        contentItem: RowLayout {
            spacing: 8

            Kirigami.Icon {
                source: navBtn.icon.name
                implicitWidth: 16
                implicitHeight: 16
                color: navBtn.highlighted ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
            }

            Controls.Label {
                text: navBtn.text
                elide: Text.ElideRight
                Layout.fillWidth: true
                color: navBtn.highlighted ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
            }
        }

        onClicked: controller.setPageIndex(targetPage)
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Left Plasma 6 navigation sidebar
            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: 176
                Kirigami.Theme.colorSet: Kirigami.Theme.View
                Kirigami.Theme.inherit: false
                color: Kirigami.Theme.backgroundColor

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 0

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.margins: 8
                        spacing: 2

                        NavItem {
                            objectName: "navSettings"
                            text: "设置"
                            icon.name: "input-mouse"
                            targetPage: 0
                        }

                        NavItem {
                            objectName: "navDevices"
                            text: "设备"
                            icon.name: "preferences-desktop-peripherals"
                            targetPage: 1
                        }

                        NavItem {
                            objectName: "navDiagnostics"
                            text: "诊断"
                            icon.name: "utilities-system-monitor"
                            targetPage: 2
                        }

                        Item { Layout.fillHeight: true }
                    }

                    Kirigami.Separator {
                        Layout.fillWidth: true
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.margins: 10
                        spacing: 7

                        Rectangle {
                            width: 8
                            height: 8
                            radius: 4
                            color: {
                                if (!controller.loaded) return Kirigami.Theme.negativeTextColor
                                if (!controller.healthy) return Kirigami.Theme.neutralTextColor
                                return Kirigami.Theme.positiveTextColor
                            }
                        }

                        Controls.Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            color: Kirigami.Theme.disabledTextColor
                            text: controller.statusFacts.state || "—"
                        }
                    }
                }
            }

            Kirigami.Separator {
                Layout.fillHeight: true
            }

            // Right content workspace
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                // Header bar with runtime summary and refresh control
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.margins: 16
                    Layout.bottomMargin: 10
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10

                        Kirigami.Heading {
                            level: 2
                            text: controller.pageIndex === 0 ? "设置"
                                : controller.pageIndex === 1 ? "设备"
                                : "诊断"
                            Layout.fillWidth: true
                        }

                        Controls.BusyIndicator {
                            running: controller.busy
                            visible: controller.busy
                            implicitWidth: 20
                            implicitHeight: 20
                        }

                        Controls.Button {
                            objectName: "refreshButton"
                            text: "刷新"
                            icon.name: "view-refresh"
                            enabled: !controller.busy
                            onClicked: controller.refresh(true)
                        }
                    }

                    Controls.Label {
                        objectName: "runtimeSummary"
                        Layout.fillWidth: true
                        text: controller.runtimeSummary
                        color: Kirigami.Theme.disabledTextColor
                        wrapMode: Text.WordWrap
                    }

                    Kirigami.InlineMessage {
                        objectName: "messageBanner"
                        Layout.fillWidth: true
                        visible: controller.bannerMessage.length > 0
                        text: controller.bannerMessage
                        type: {
                            if (controller.configError.length > 0 || !controller.healthy) {
                                return Kirigami.MessageType.Error
                            }
                            if (controller.conflict) {
                                return Kirigami.MessageType.Warning
                            }
                            return Kirigami.MessageType.Information
                        }
                        actions: [
                            Kirigami.Action {
                                text: "复制配置路径"
                                icon.name: "edit-copy"
                                visible: controller.configError.length > 0
                                onTriggered: controller.copyText(controller.configFile)
                            }
                        ]
                    }
                }

                Kirigami.Separator {
                    Layout.fillWidth: true
                }

                // Scrollable page stack
                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: controller.pageIndex

                    SettingsPage {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                    }

                    DevicesPage {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                    }

                    DiagnosticsPage {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                    }
                }
            }
        }

        Kirigami.Separator {
            Layout.fillWidth: true
        }

        // Persistent bottom draft action bar
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: footerRow.implicitHeight + 20
            Kirigami.Theme.colorSet: Kirigami.Theme.Window
            color: Kirigami.Theme.backgroundColor

            RowLayout {
                id: footerRow
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                anchors.topMargin: 10
                anchors.bottomMargin: 10
                spacing: 10

                Controls.Label {
                    objectName: "draftStateLabel"
                    text: controller.draftStateText
                    color: controller.conflict
                        ? Kirigami.Theme.negativeTextColor
                        : controller.dirty
                            ? Kirigami.Theme.neutralTextColor
                            : Kirigami.Theme.disabledTextColor
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                Controls.Button {
                    objectName: "revertButton"
                    text: "撤销修改"
                    icon.name: "edit-undo"
                    enabled: controller.canRevert
                    onClicked: controller.revert()
                }

                Controls.Button {
                    objectName: "applyButton"
                    text: "应用"
                    icon.name: "dialog-ok-apply"
                    highlighted: true
                    enabled: controller.canApply
                    onClicked: controller.apply()
                }
            }
        }
    }
}
