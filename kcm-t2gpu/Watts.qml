// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import org.kde.plasma.components as PC
import org.kde.kirigami as K
import org.kde.t2gpu 1.0

RowLayout {
    id: root
    spacing: K.Units.smallSpacing
    PowerMeter { id: meter }
    Timer {
        interval: 2000
        running: root.visible && (root.Window.window?.visible ?? false)
        triggeredOnStart: true
        repeat: true
        onTriggered: meter.sample()
    }
    PC.Label {
        text: meter.label
        font: K.Theme.smallFont
        opacity: 0.8
    }
    PC.Label { text: meter.watts; font: K.Theme.smallFont }
    Item { Layout.fillWidth: true }
    PC.Label {
        visible: meter.gpu.length > 0
        text: "AMD PPT"
        font: K.Theme.smallFont
        opacity: 0.8
    }
    PC.Label { text: meter.gpu; font: K.Theme.smallFont }
}
