// SPDX-License-Identifier: GPL-2.0-or-later
#include "policy.h"
#include "trial.h"
#include <QApplication>
#include <QtDBus>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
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
    void attempt(int next, bool automatic)
    {
        if (trial.pending()) return;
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
        if (automatic) {
            prompt.setText(tr("桌面已试用 %1 合成。画面正常吗？").arg(next ? "Intel 核显" : "AMD 独显"));
            prompt.show();
            prompt.raise();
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
        const int gpu = current();
        QString reason;
        if (!boot) reason = "切换需要从第 4 项双显卡模式启动";
        else if (!dual()) reason = "两张显卡的渲染节点尚未就绪";
        else if (gpu < 0) reason = "KWin 切换接口不可用";
        QJsonObject state{{"current",gpu},{"reason",reason},{"profile",profile},
                          {"follow",following()},{"message",message},{"pending",trial.pending()},
                          {"seconds",trial.seconds(clock.elapsed())},{"target",trial.target}};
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
