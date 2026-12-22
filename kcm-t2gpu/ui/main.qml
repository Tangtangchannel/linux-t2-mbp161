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
    readonly property var p: s.power ?? ({})
    readonly property var modeNames: ({"assist":"主要独显","amd-only":"仅独显","intel-only":"仅 Intel","hybrid":"Hybrid"})
    readonly property var profiles: ({"power-saver":"省电", "balanced":"平衡", "performance":"性能"})
    readonly property string currentGpu: s.current === 0 ? "AMD Radeon Pro 5300M" : s.current === 1 ? "Intel UHD Graphics 630" : "未知"
    readonly property string powerLabel: p.pci === "D0" ? "已供电" : p.pci === "D3cold" ? "已断电" : p.pci === "D3hot" ? "低功耗" : "状态未知"
    GpuController { id: gpu }
    Timer {
        interval: page.s.busy ? 500 : 2000
        running: page.visible && (page.Window.window?.visible ?? false)
        triggeredOnStart: true
        repeat: true
        onTriggered: gpu.refresh()
    }
    component Hint: QQC.Label {
        Layout.fillWidth: true
        wrapMode: Text.Wrap
        opacity: 0.82
        textFormat: Text.PlainText
    }
    component Detail: RowLayout {
        property string title
        property string value
        Layout.fillWidth: true
        QQC.Label { text: parent.title; opacity: 0.8 }
        QQC.Label { text: parent.value; Layout.fillWidth: true; horizontalAlignment: Text.AlignRight; wrapMode: Text.Wrap }
    }
    ColumnLayout {
        spacing: K.Units.largeSpacing
        K.Heading { level: 2; text: "显卡模式" }
        Repeater {
            model: [
                {key:"assist", title:"主要独显", info:"AMD 直连内屏，Intel 可辅助渲染", op:"online"},
                {key:"amd-only", title:"仅独显", info:"由 AMD 驱动，停用 Intel 核显与视频加速", op:"offline"},
                {key:"intel-only", title:"仅 Intel", info:"Intel 接管内屏，停用 AMD 驱动及其外接屏", op:""}
            ]
            QQC.ItemDelegate {
                id: choice
                required property var modelData
                readonly property bool current: page.p.mode === modelData.key
                readonly property bool live: (modelData.key === "assist" && !!page.p.canAttach)
                    || (modelData.key === "amd-only" && !!page.p.canDetach)
                Layout.fillWidth: true
                highlighted: current
                hoverEnabled: !current
                focusPolicy: current ? Qt.NoFocus : Qt.StrongFocus
                enabled: current || (!page.s.busy && !!page.p.allowPlan)
                Accessible.name: modelData.title + "，" + actionLabel.text
                onClicked: if (!current) gpu.power(live ? modelData.op : modelData.key)
                contentItem: RowLayout {
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: K.Units.smallSpacing
                        QQC.Label { text: choice.modelData.title; font.bold: choice.current }
                        Hint { text: choice.modelData.info; font: K.Theme.smallFont }
                    }
                    QQC.Label {
                        id: actionLabel
                        text: choice.current ? "✓  当前" : choice.live ? "本次会话…" : "需重启…"
                    }
                }
            }
        }
        RowLayout {
            Layout.fillWidth: true
            visible: !!page.p.planned
            Hint { text: "一次性启动 · " + (page.modeNames[page.p.planned] ?? "其他启动项，不会覆盖") }
            QQC.Button {
                visible: page.p.planned !== "other"
                enabled: !page.s.busy
                text: "撤销预约…"
                onClicked: gpu.power("cancel")
            }
        }
        Hint {
            visible: !!page.p.canDetach
            text: "请先退出使用核显的应用。下线会解绑驱动，无法保证零伏。仍有占用时可预约下次仅独显启动。"
        }
        QQC.Button {
            visible: !!page.p.canDetach && !!page.p.allowPlan
            enabled: !page.s.busy
            text: "下次启动仅独显…"
            onClicked: gpu.power("amd-only")
        }
        K.InlineMessage {
            Layout.fillWidth: true
            visible: text.length > 0
            text: page.s.message || ""
        }
        K.Separator { Layout.fillWidth: true }
        K.Heading { level: 2; text: "桌面与显示" }
        Detail { title: "Intel UHD Graphics 630"; value: page.p.intelStatus || "读取中" }
        Detail { title: "核显空闲节能 · RC6"; visible: !!page.p.rc6; value: page.p.rc6 || "" }
        Detail { title: "桌面合成"; value: page.currentGpu }
        Detail { title: "内屏输出"; value: page.p.panel || "未检测到" }
        RowLayout {
            Layout.fillWidth: true
            Repeater {
                model: ["AMD 独显", "Intel 核显"]
                QQC.Button {
                    required property int index
                    required property string modelData
                    Layout.fillWidth: true
                    text: modelData + (page.s.current === index ? " · 当前" : "")
                    highlighted: page.s.current === index
                    enabled: page.s.reason === "" && !page.s.busy && page.s.current !== index
                    onClicked: gpu.select(index)
                }
            }
        }
        Hint {
            text: (page.s.reason ? page.s.reason + "。" : "") + "只切换 KWin 桌面合成，游戏和内屏输出保持原样。试用后 15 秒内未确认会自动恢复。"
        }
        QQC.Button {
            visible: !!page.s.pending
            enabled: page.s.current === page.s.target && page.s.seconds > 0
            text: "保留更改 · " + (page.s.seconds ?? 0) + " 秒后自动恢复"
            onClicked: gpu.confirm()
        }
        K.Separator { Layout.fillWidth: true }
        K.Heading { level: 2; text: "独显供电" }
        Detail { title: "AMD Radeon Pro 5300M"; value: !page.p.amdBound ? "驱动未加载" : page.powerLabel + (page.p.pci ? " · " + page.p.pci : "") }
        Detail {
            title: "核心电压读数 · 性能档"
            value: (page.p.voltage || "暂无读数") + "  ·  " + (page.p.dpm === "auto" ? "自动调频" : page.p.dpm || "未知")
            visible: !!page.p.amdBound && page.p.pci === "D0"
        }
        Hint { text: page.p.amdBound === false ? "禁用驱动不等于物理断电。独显供电管理需要第 2 项 Hybrid。" : page.p.powerReason || "正在检查供电状态…" }
        RowLayout {
            QQC.Button {
                text: "关闭供电…"
                icon.name: "system-shutdown"
                enabled: !!page.p.canOff && !page.s.busy
                onClicked: gpu.power("off")
            }
            QQC.Button {
                text: "恢复供电…"
                icon.name: "system-run"
                enabled: !!page.p.canOn && !page.s.busy
                onClicked: gpu.power("on")
            }
            QQC.Button {
                text: "恢复自动调频…"
                visible: !!page.p.canAuto
                enabled: !page.s.busy
                onClicked: gpu.power("auto")
            }
        }
        QQC.CheckBox {
            text: "Hybrid 登录时仅让 KWin 使用 Intel"
            checked: !!page.p.isolated
            enabled: page.p.isolated !== undefined && !page.s.busy
            onClicked: {
                checked = Qt.binding(() => !!page.p.isolated)
                gpu.power(page.p.isolated ? "normal" : "isolate")
            }
        }
        Hint {
            text: "仅影响第 2 项。下次登录后可释放 KWin 占用的独显，AMD 外接屏将不可用。关闭此选项并重新登录可恢复。手动断电后请先复电，也可以用 t2-gpu-game 启动游戏。"
        }
        K.Separator { Layout.fillWidth: true }
        K.Heading { level: 2; text: "电源方案 · " + (page.profiles[page.s.profile] ?? "未知") }
        QQC.Switch {
            text: "方案变化时提示切换合成显卡"
            checked: !!page.s.follow
            enabled: page.s.follow !== undefined && !page.s.busy
            onToggled: gpu.follow(checked)
        }
        Hint { text: "第 4 项下，省电建议使用 Intel，平衡和性能建议使用 AMD。每次都需要确认，不会自动断电。" }
    }
}
