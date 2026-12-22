// SPDX-License-Identifier: GPL-2.0-or-later
#include "policy.h"
#include "trial.h"
#include <QApplication>
#include <QtDBus>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <QProcess>
#include <QPointer>
#include <functional>
#include <QElapsedTimer>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>

static const QString pp = "org.freedesktop.UPower.PowerProfiles";
static const QString ppPath = "/org/freedesktop/UPower/PowerProfiles";
static const QString properties = "org.freedesktop.DBus.Properties";

static QByteArray readFile(const QString &name)
{
    QFile f(name);
    return f.open(QIODevice::ReadOnly) ? f.readAll().trimmed() : QByteArray();
}

#include "powerstate.h"

static QString render(QString slot, QByteArray vendor, QByteArray device)
{
    const auto base = "/sys/bus/pci/devices/" + slot;
    if (readFile(base + "/vendor") != vendor || readFile(base + "/device") != device) return {};
    const auto nodes = QDir(base + "/drm").entryList({"renderD[0-9]*"}, QDir::Dirs | QDir::System);
    if (nodes.size() != 1) return {};
    QFileInfo node("/dev/dri/" + nodes.first());
    return node.isReadable() && node.isWritable() ? node.filePath() : QString();
}

// Only this session process talks to KWin. Plasma and System Settings use
// asynchronous calls and share one trial, even across popup close/reopen.
class Session : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.T2Gpu")
    QSettings config{"t2-gpu", "desktop"};
    QElapsedTimer clock;
    QTimer timer;
    Trial trial;
    QString nodes[2];
    QString profile;
    QString message;
    const bool boot = allowBoot(readFile("/proc/cmdline").toStdString());
    QMessageBox prompt;
    QPushButton *keep;
    bool following() const { return config.value("follow", true).toBool(); }

    QDBusMessage kwin(const QString &method, const QString &path = {})
    {
        auto msg = QDBusMessage::createMethodCall("org.kde.KWin", "/Compositor",
                                                  "org.kde.kwin.Compositing", method);
        if (!path.isEmpty()) msg << path;
        return QDBusConnection::sessionBus().call(msg, QDBus::Block, 2500);
    }
    int current()
    {
        QDBusReply<QString> reply = kwin("primaryGpuPath");
        const auto path = reply.value();
        if (!reply.isValid() || path.isEmpty()) return -1;
        return path == nodes[0] ? 0 : path == nodes[1] ? 1 : -1;
    }
    bool dual() const { return !nodes[0].isEmpty() && !nodes[1].isEmpty(); }
    void finish(const QString &notice)
    {
        timer.stop();
        trial.clear();
        prompt.hide();
        message = notice;
    }
    void tick()
    {
        if (!trial.pending()) return;
        const auto now = clock.elapsed();
        const int left = trial.seconds(now);
        keep->setText(tr("保留更改（%1 秒）").arg(left));
        keep->setEnabled(left > 0);
        if (left) return;
        switch (trial.outcome(current(), now)) {
        case Outcome::Reverted: finish("已自动恢复原来的显卡"); break;
        case Outcome::CheckFailed: finish("无法验证回退结果，请检查当前显卡"); break;
        case Outcome::Waiting: break;
        }
    }
    QPointer<QMessageBox> question;
    QProcess helper;
    bool busy() const { return question || helper.state() != QProcess::NotRunning || trial.pending(); }

    void ask(const QString &title, const QString &body, const QString &label, std::function<void()> apply)
    {
        if (busy()) return;
        auto box = new QMessageBox(QMessageBox::Question, "显卡切换", title);
        question = box;
        box->setInformativeText(body);
        auto accept = box->addButton(label, QMessageBox::AcceptRole);
        auto reject = box->addButton("取消", QMessageBox::RejectRole);
        box->setDefaultButton(reject);
        box->setEscapeButton(reject);
        connect(box, &QMessageBox::finished, this, [this,box,accept,apply](int result) {
            const bool accepted = result >= 0 && box->clickedButton() == accept;
            question.clear();
            box->deleteLater();
            if (accepted) apply();
        });
        QTimer::singleShot(45000, box, &QDialog::reject);
        box->show();
        box->raise();
        box->activateWindow();
    }

    void attempt(int next, bool automatic)
    {
        if (busy()) return;
        const int from = current();
        if (!trial.canStart(from,next,dual(),boot)) return;
        const QString source = next ? "AMD 独显" : "Intel 核显";
        const QString target = next ? "Intel 核显" : "AMD 独显";
        const QString selected = profile;
        const QString why = automatic ? "电源方案已变化，建议更换桌面合成显卡。" : "";
        ask("将桌面合成从 " + source + " 切换到 " + target + "？",
            why + "内屏仍由 AMD 输出。游戏和其他应用保持原样。画面可能短暂闪烁，请在 15 秒内确认，否则自动恢复。",
            "试用 " + target, [this,next,from,selected,automatic] {
                if (current()!=from || (automatic && (!following() || profile!=selected))) {
                    message = "显卡或电源方案已变化，请重新选择";
                    return;
                }
                applyTrial(next);
            });
    }

    void runHelper(const QString &op) {
        message="正在等待认证或验证设备状态…";
        helper.start("/usr/bin/pkexec", {"--disable-internal-agent","/usr/lib/t2-gpu/power",op});
    }
    void applyTrial(int next)
    {
        if (busy()) return;
        const int from = current();
        if (!trial.canStart(from, next, dual(), boot)) return;
        const auto start = clock.elapsed();
        QDBusReply<bool> reply = kwin("tryPrimaryGpu", nodes[next]);
        if (!reply.isValid() || !reply.value()) {
            message = "KWin 未接受切换，请检查会话和显卡状态";
            return;
        }
        message.clear();
        trial.started(from, next, start);
        timer.start(500);
        tick();
        {
            prompt.setText(tr("桌面已试用 %1 合成。画面正常吗？").arg(next ? "Intel 核显" : "AMD 独显"));
            prompt.show();
            prompt.raise();
            prompt.activateWindow();
        }
    }
    QString getProfile()
    {
        auto msg = QDBusMessage::createMethodCall(pp, ppPath, properties, "Get");
        msg << pp << "ActiveProfile";
        QDBusReply<QDBusVariant> reply = QDBusConnection::systemBus().call(msg, QDBus::Block, 1500);
        return reply.value().variant().toString();
    }
private Q_SLOTS:
    void profilesChanged(const QString &iface, const QVariantMap &values, const QStringList &invalidated)
    {
        if (iface != pp || (!values.contains("ActiveProfile") && !invalidated.contains("ActiveProfile"))) return;
        const QString next = getProfile();
        if (profile == next) return;
        const bool change = preferred(profile.toStdString()) >= 0;
        profile = next;
        if (change && following() && boot && dual() && !trial.pending()) {
            const int gpu = preferred(profile.toStdString());
            if (gpu >= 0) attempt(gpu, true);
        }
    }
public:
    Session()
    {
        nodes[0] = render("0000:03:00.0", "0x1002", "0x7340");
        nodes[1] = render("0000:00:02.0", "0x8086", "0x3e9b");
        clock.start();
        connect(&helper, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
            if (err==QProcess::FailedToStart) message = "无法启动管理员认证工具";
        });
        connect(&helper, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            if (status != QProcess::NormalExit) message = "供电操作中断，请核实设备状态";
            else if (code == 126 || code == 127) message = "认证已取消或未获授权";
            else {
                message = QString::fromUtf8(code ? helper.readAllStandardError() : helper.readAllStandardOutput()).trimmed().left(240);
                if (message.isEmpty()) message = "未收到供电操作结果，请核实设备状态";
            }
        });
        prompt.setWindowTitle("显卡切换");
        prompt.setInformativeText("未确认时，KWin 会在 15 秒后自动恢复。");
        keep = prompt.addButton("保留更改", QMessageBox::AcceptRole);
        auto cancel = prompt.addButton("等待恢复", QMessageBox::RejectRole);
        prompt.setDefaultButton(cancel);
        connect(keep, &QPushButton::clicked, this, &Session::Confirm);
        connect(&timer, &QTimer::timeout, this, &Session::tick);
        auto sys = QDBusConnection::systemBus();
        sys.connect(pp, ppPath, properties, "PropertiesChanged", this,
                    SLOT(profilesChanged(QString,QVariantMap,QStringList)));
        profile = getProfile(); // Never change the renderer merely on login.
    }
public Q_SLOTS:
    void Power(const QString &op) {
        if (busy()) return;
        const auto info = powerInfo(current());
        if (op=="offline" || op=="online") {
            const bool off = op=="offline";
            const QString flag = off ? "canDetach" : "canAttach";
            if (!info.value(flag).toBool()) { message="未满足核显操作条件，请先确认 AMD 正在驱动内屏和桌面"; return; }
            ask(off ? "立即下线 Intel 核显？" : "重新启用 Intel 核显？",
                off ? "将解除 i915 绑定，本次启动内核显渲染和视频加速将不可用。请先保存工作。若有程序占用会中止，可改选重启后仅独显。"
                    : "将重新绑定 i915 并核对渲染节点。内屏和桌面仍由 AMD 驱动，部分程序需要重新启动。",
                off ? "确认下线" : "重新启用", [this,op,flag] {
                    if (!powerInfo(current()).value(flag).toBool()) { message="设备状态已变化，已取消操作"; return; }
                    runHelper(op);
                });
            return;
        }
        if (op=="assist" || op=="intel-only" || op=="amd-only" || op=="cancel") {
            const bool cancel = op=="cancel";
            const auto planned = info.value("planned").toString();
            if (cancel ? (planned.isEmpty() || planned=="other") : !info.value("allowPlan").toBool()) return;
            const auto target = cancel ? planned : op;
            QString mode = target=="assist" ? "第 4 项 · 主要独显" :
                           target=="amd-only" ? "第 3 项 · 仅独显" : "第 1 项 · 仅 Intel";
            QString detail = target=="assist" ? "AMD 直连内屏，Intel 可协助渲染。" :
                             target=="amd-only" ? "AMD 驱动内屏，启动时屏蔽 i915。核显加速将不可用。" :
                             "切换到 Intel 内屏启动项及其内核，屏蔽 amdgpu。AMD 游戏加速和部分外接屏将不可用。";
            ask(cancel ? "撤销下次启动的「"+mode+"」？" : "下次启动使用「"+mode+"」？",
                cancel ? "保留原有默认启动项，当前会话不变。" : detail + "仅生效一次，不会立即重启或修改默认启动项。请保存工作后手动重启。",
                cancel ? "撤销预约" : "安排下次启动", [this,target,cancel] {
                    runHelper(cancel ? "cancel-"+target : target);
                });
            return;
        }
        if (op=="isolate" || op=="normal") {
            const bool enable = op=="isolate";
            if (info.value("isolated").toBool()==enable) return;
            ask(enable ? "下次 Hybrid 登录只让 KWin 使用 Intel？" : "恢复 KWin 的默认显卡选择？",
                enable ? "只影响第 2 项 Hybrid。登录后 AMD 外接屏将不可用，独显仍可渲染游戏。此操作不会自动断电。" :
                         "下次登录时 KWin 可以重新打开独显，可能阻止手动断电。",
                "保存登录设置", [this,enable] {
                    QFile flag(desktopFlag());
                    bool ok = enable ? QDir().mkpath(QFileInfo(flag).absolutePath()) && flag.open(QIODevice::WriteOnly|QIODevice::NewOnly)
                                     : flag.remove();
                    message = ok ? "设置已保存，下次登录生效" : "无法保存设置，请检查配置目录";
                });
            return;
        }
        QString title, body, label, field;
        if (op=="off") {
            field="canOff"; title="确认关闭 AMD 独显供电？"; label="确认断电";
            body="实验功能。Intel 将继续驱动内屏，AMD 渲染、外接屏和 HDMI 音频会暂停。请先保存工作。复电失败时可能需要重启。";
        } else if (op=="on") {
            field="canOn"; title="恢复 AMD 独显供电？"; label="确认复电";
            body="驱动将重新初始化独显并检查渲染节点。内屏继续使用 Intel，功耗可能上升。";
        } else if (op=="auto") {
            field="canAuto"; title="恢复 AMD 自动调频？"; label="恢复自动调频";
            body="将覆盖当前的手动性能档，由驱动按负载调节频率，不修改电压表。";
        } else return;
        if (!info.value(field).toBool()) { message = "当前状态不允许此操作"; return; }
        ask(title, body, label, [this,op,field] {
            if (!powerInfo(current()).value(field).toBool()) {
                message="设备状态已变化，已取消操作";
                return;
            }
            runHelper(op);
        });
    }
    void Select(int next) { attempt(next, false); }
    void Follow(bool on) {
        config.setValue("follow", on);
        config.sync();
        message = config.status() == QSettings::NoError ? QString() : tr("保存设置失败");
    }
    void Confirm() {
        if (!trial.pending()) return;
        const int actual = current();
        if (!trial.canConfirm(actual, clock.elapsed())) return;
        QDBusReply<bool> reply = kwin("confirmPrimaryGpu", nodes[trial.target]);
        if (reply.isValid() && reply.value() && current() == trial.target)
            finish("已保留更改");
        else
            message = "确认失败，等待 KWin 回退";
    }
    QString State() {
        nodes[0] = render("0000:03:00.0", "0x1002", "0x7340");
        nodes[1] = render("0000:00:02.0", "0x8086", "0x3e9b");
        const int gpu = current();
        QString reason;
        if (!boot) reason = "实时切换桌面合成需第 4 项";
        else if (!dual()) reason = "请先恢复核显或检查双卡驱动";
        else if (gpu < 0) reason = "KWin 切换接口不可用";
        QJsonObject state{{"current",gpu},{"reason",reason},{"profile",profile},
                          {"follow",following()},{"message",message},{"pending",trial.pending()},
                          {"seconds",trial.seconds(clock.elapsed())},{"target",trial.target}};
        state.insert("busy",busy());
        state.insert("power",powerInfo(gpu));
        return QString::fromUtf8(QJsonDocument(state).toJson(QJsonDocument::Compact));
    }
};
int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    auto bus = QDBusConnection::sessionBus();
    if (!bus.registerService("org.kde.T2Gpu")) return 0;
    Session session;
    if (!bus.registerObject("/Gpu", &session, QDBusConnection::ExportAllSlots)) return 1;
    return app.exec();
}
#include "session.moc"
