// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "power.h"
#include <QStandardPaths>

static const QString amd = "/sys/bus/pci/devices/0000:03:00.0/";
static const QString intel = "/sys/bus/pci/devices/0000:00:02.0/";
static QString desktopFlag() {
    return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + "/t2-gpu/intel-desktop";
}

static QJsonObject powerInfo(int current)
{
    const auto cmd = readFile("/proc/cmdline").split(' ');
    bool hybrid = cmd.contains("apple_gmux.force_igd=1") && !cmd.contains("apple_gmux.force_dis=1")
                && !cmd.contains("i915.disable_display=1");
    QString pci = readFile(amd + "power_state");
    QString runtime = readFile(amd + "power/runtime_status");
    const bool awake = pci == "D0";
    QString panel;
    bool outputsIdle = true;
    for (const auto &base : {amd, intel}) {
        QDir drm(base + "drm");
        for (const auto &card : drm.entryList({"card[0-9]*"},QDir::Dirs)) {
            QDir ports(drm.filePath(card));
            const auto names = ports.entryList({card+"-*"}, QDir::Dirs);
            if (base == amd && names.isEmpty()) outputsIdle = false;
            for (const auto &name : names) {
                const QString port = ports.filePath(name) + "/";
                const bool enabled = readFile(port+"enabled") == "enabled";
                if (name.contains("-eDP-") && enabled)
                    panel = panel.isEmpty() ? (base == amd ? "AMD" : "Intel") : "未知";
                if (base == amd && (enabled || (awake && readFile(port+"status") != "disconnected")))
                    outputsIdle = false;
            }
        }
    }
    const auto audio = readFile("/sys/bus/pci/devices/0000:03:00.1/power/runtime_status");
    bool valid = readFile("/sys/class/dmi/id/product_name") == "MacBookPro16,1" &&
                 readFile(amd+"vendor") == "0x1002" && readFile(amd+"device") == "0x7340";
    const PowerState state{hybrid, panel=="Intel", current==1, awake, audio=="suspended",
                           outputsIdle, readFile(amd+"power/control")=="on",
                           valid && (awake ? runtime=="active" : (pci=="D3cold" || pci=="D3hot"))};
    QString dpm, voltage, reason;
    if (valid && awake && runtime=="active") {
        dpm = readFile(amd+"power_dpm_force_performance_level");
        QDir hw(amd+"hwmon");
        for (auto dir : hw.entryList({"hwmon*"}, QDir::Dirs)) {
            const QString path = hw.filePath(dir)+"/";
            if (readFile(path+"in0_label") != "vddgfx") continue;
            int mv = readFile(path+"in0_input").toInt();
            if (mv>0 && mv<2000) voltage = QString::number(mv)+" mV";
        }
    }
    if (!valid) reason = "未识别到受支持的 AMD 独显";
    else if (!hybrid || !state.intelPanel)
        reason = panel=="AMD" ? "内屏由 AMD 驱动，断电会黑屏。需要从第 2 项 Hybrid 启动。" :
                                  "需要第 2 项 Hybrid，并由 Intel 驱动内屏。";
    else if (!state.ready) reason = "独显电源状态尚未就绪";
    else if (!awake) reason = "启动独显应用或连接外屏前，请先恢复供电。";
    else if (!state.intelDesktop) reason = "请先让 Intel 接管桌面合成。";
    else if (!outputsIdle) reason = "请先断开 AMD 上的显示器。";
    else if (!state.audioIdle) reason = "HDMI 音频尚未休眠。";
    else if (!state.manual) reason = "驱动正在管理电源，已禁用手动断电。";
    else reason = "断电前会再次检查独显占用。请先退出游戏和其他独显应用。";
    const bool assist = allowBoot(readFile("/proc/cmdline").toStdString());
    const bool bound = QFileInfo(intel+"driver").symLinkTarget().endsWith("/i915");
    const bool offline = !QFileInfo::exists(intel+"driver")
        && QDir(intel+"drm").entryList({"renderD*","card[0-9]*"},QDir::Dirs).isEmpty();
    const bool detached = assist && offline && readFile(intel+"driver_override")=="t2-gpu-offline";
    const bool amdScreen = panel=="AMD" && current==0 && awake && valid;
    const auto intelPm = readFile(intel+"power/runtime_status");
    QString intelStatus = offline ? "未绑定驱动" : !bound ? "状态未知" :
        intelPm=="suspended" ? "已休眠" : intelPm=="active" ? "可用" : "状态切换中";
    // Reading rc6_enable uses the cached i915 flag. Reading the residency
    // counter would wake the GPU and perturb idle state on this kernel.
    QString rc6;
    if (bound) {
        QDir drm(intel+"drm");
        for (const auto &card : drm.entryList({"card[0-9]*"}, QDir::Dirs)) {
            const auto flag = readFile(drm.filePath(card)+"/power/rc6_enable");
            if (flag=="1" || flag=="0") rc6 = flag=="1" ? "已启用" : "未启用";
        }
    }
    QString mode = "unknown";
    if (panel=="AMD" && offline) mode="amd-only";
    else if (panel=="AMD" && bound && assist) mode="assist";
    else if (panel=="Intel" && bound && !QFileInfo::exists(amd+"driver") && cmd.contains("module_blacklist=amdgpu")) mode="intel-only";
    else if (panel=="Intel" && hybrid) mode="hybrid";

    const QString oncePath="/sys/firmware/efi/efivars/LoaderEntryOneShot-4a67b082-0a4c-41cf-b6c7-440b29bb8c4f";
    QString planned;
    if (QFileInfo::exists(oncePath)) {
        const QByteArray name = readFile(oncePath).mid(4).replace(QByteArray(1,'\0'),QByteArray());
        if (name=="01-igpu.conf") planned="intel-only";
        else if (name=="05-amd-zen.conf") planned="amd-only";
        else if (name=="06-amd-assist.conf") planned="assist";
        else planned="other";
    }
    const bool allowPlan = planned.isEmpty() && readFile("/sys/class/dmi/id/product_name")=="MacBookPro16,1";
    return {{"mode",mode},{"rc6",rc6},{"amdBound",QFileInfo::exists(amd+"driver")},{"intelStatus",intelStatus},{"planned",planned},{"allowPlan",allowPlan},
            {"canDetach",assist && bound && amdScreen},{"canAttach",detached && amdScreen},
            {"panel",panel},{"pci",pci},{"runtime",runtime},{"dpm",dpm},{"voltage",voltage},
            {"canOff",state.canOff()},{"canOn",state.canOn()},{"powerReason",reason},
            {"canAuto",valid && awake && runtime=="active" && !dpm.isEmpty() && dpm!="auto"},
            {"isolated",QFile::exists(desktopFlag())},{"hybrid",hybrid}};
}
