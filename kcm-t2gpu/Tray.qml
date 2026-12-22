// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PC
import org.kde.kirigami as K
import org.kde.kcmutils as KCM
import org.kde.t2gpu 1.0

ColumnLayout {
    id: root
    spacing: 0
    readonly property var s: gpu.state
    GpuController { id: gpu }
    Timer {
        interval: root.s.pending ? 500 : 2000
        running: root.visible && (root.Window.window?.visible ?? false)
        triggeredOnStart: true
        repeat: true
        onTriggered: gpu.refresh()
    }
    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: K.Units.smallSpacing
        Layout.rightMargin: K.Units.smallSpacing
        K.Icon {
            source: "video-display"
            implicitWidth: K.Units.iconSizes.medium
            implicitHeight: implicitWidth
        }
        PC.Label { text: root.s.current === 0 ? "桌面 · AMD" : root.s.current === 1 ? "桌面 · Intel" : "桌面合成"; Layout.fillWidth: true }
        Repeater {
            model: ["AMD", "Intel"]
            PC.Button {
                required property int index
                required property string modelData
                text: modelData
                checked: root.s.current === index
                enabled: root.s.reason === "" && !root.s.busy && root.s.current !== index
                onClicked: gpu.select(index)
            }
        }
        PC.ToolButton {
            icon.name: "configure"
            Accessible.name: "配置显卡切换"
            onClicked: KCM.KCMLauncher.openSystemSettings("kcm_t2gpu")
        }
    }
    PC.Label {
        Layout.leftMargin: K.Units.smallSpacing
        Layout.fillWidth: true
        font: K.Theme.smallFont
        opacity: 0.8
        wrapMode: Text.Wrap
        text: root.s.message || (root.s.power?.pci ? "AMD " + root.s.power.pci + " · " : "") + (root.s.reason || (root.s.follow ? "跟随电源方案" : "手动选择"))
        visible: !root.s.pending
    }
    PC.Button {
        Layout.fillWidth: true
        visible: !!root.s.pending
        enabled: root.s.current === root.s.target && root.s.seconds > 0
        text: "保留更改 · " + (root.s.seconds ?? 0) + " 秒后自动恢复"
        onClicked: gpu.confirm()
    }
}
