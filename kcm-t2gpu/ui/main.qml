// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Controls as QQC
import QtQuick.Layouts
import org.kde.kirigami as K
import org.kde.kcmutils as KCM
import org.kde.t2gpu 1.0

KCM.SimpleKCM {
    id: page
    readonly property var s: gpu.state
    readonly property var profiles: ({"power-saver":"省电", "balanced":"平衡", "performance":"性能"})
    GpuController { id: gpu }
    Timer {
        interval: page.s.pending ? 500 : 2000
        running: page.visible && (page.Window.window?.visible ?? false)
        triggeredOnStart: true
        repeat: true
        onTriggered: gpu.refresh()
    }
    ColumnLayout {
        spacing: K.Units.largeSpacing
        K.Heading { level: 2; text: "桌面合成" }
        QQC.Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: "切换 KWin 绘制桌面所用的显卡。内屏输出和正在运行的游戏保持原样。"
        }
        K.InlineMessage {
            Layout.fillWidth: true
            visible: text.length > 0
            text: page.s.reason || page.s.message || ""
        }
        Repeater {
            model: ["AMD Radeon Pro 5300M · 独显", "Intel UHD Graphics 630 · 核显"]
            QQC.ItemDelegate {
                required property int index
                required property string modelData
                Layout.fillWidth: true
                text: modelData + (highlighted ? "    当前" : "")
                highlighted: page.s.current === index
                enabled: page.s.reason === "" && !page.s.pending
                checkable: false
                onClicked: gpu.select(index)
            }
        }
        QQC.Button {
            visible: !!page.s.pending
            enabled: page.s.current === page.s.target && page.s.seconds > 0
            text: "保留更改 · " + (page.s.seconds ?? 0) + " 秒后自动恢复"
            onClicked: gpu.confirm()
        }
        K.Separator { Layout.fillWidth: true }
        RowLayout {
            Layout.fillWidth: true
            K.Heading { level: 2; text: "电源方案"; Layout.fillWidth: true }
            QQC.Label { text: "当前方案 · " + (page.profiles[page.s.profile] ?? "未知") }
        }
        QQC.Switch {
            text: "跟随电源方案切换显卡"
            checked: !!page.s.follow
            enabled: page.s.follow !== undefined && !page.s.pending
            onToggled: gpu.follow(checked)
        }
        QQC.Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: "省电使用 Intel 核显，平衡和性能使用 AMD 独显。双显卡模式下，在下次更换方案时生效。手动选择会保留到那时。"
        }
        QQC.Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            opacity: 0.8
            text: "每次切换后，请在 15 秒内确认画面正常。超时后 KWin 会自动恢复。"
        }
    }
}
