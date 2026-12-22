// SPDX-License-Identifier: GPL-2.0-or-later
#include "policy.h"
#include <QQmlExtensionPlugin>
#include <QtQml/qqml.h>
#include <QtDBus>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>

class GpuController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    QVariantMap data;
    bool waiting = false;
    static QDBusMessage request(const QString &name)
    {
        return QDBusMessage::createMethodCall("org.kde.T2Gpu", "/Gpu", "org.kde.T2Gpu", name);
    }
    void action(QDBusMessage msg)
    {
        auto *job = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg, 6000), this);
        connect(job, &QDBusPendingCallWatcher::finished, this, [this,job] {
            job->deleteLater();
            refresh();
        });
    }
public:
    QVariantMap state() const { return data; }
    Q_INVOKABLE void select(int next) { action(request("Select") << next); }
    Q_INVOKABLE void power(const QString &op) { action(request("Power") << op); }
    Q_INVOKABLE void follow(bool on) { action(request("Follow") << on); }
    Q_INVOKABLE void confirm() { action(request("Confirm")); }
    Q_INVOKABLE void refresh() {
        if (waiting) return;
        waiting = true;
        auto *job = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request("State"), 5500), this);
        connect(job, &QDBusPendingCallWatcher::finished, this, [this,job] {
            waiting = false;
            QDBusPendingReply<QString> reply = *job;
            job->deleteLater();
            auto next = QJsonDocument::fromJson(reply.value().toUtf8()).object().toVariantMap();
            if (next.isEmpty()) next = {{"reason","显卡服务暂时不可用"},{"current",-1}};
            if (next != data) {
                data = next;
                Q_EMIT changed();
            }
        });
    }
Q_SIGNALS:
    void changed();
};

class PowerMeter : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString label READ label NOTIFY changed)
    Q_PROPERTY(QString watts READ watts NOTIFY changed)
    Q_PROPERTY(QString gpu READ gpu NOTIFY changed)
    QString title, value, ppt;
    static QByteArray read(const QString &path) {
        QFile f(path);
        return f.open(QIODevice::ReadOnly) ? f.readAll().trimmed() : QByteArray();
    }
    static QString format(double watts) {
        return watts >= 0 && watts < 1000 ? QString::number(watts, 'f', 1) + " W" : QStringLiteral("—");
    }
public:
    QString label() const { return title; }
    QString watts() const { return value; }
    QString gpu() const { return ppt; }
    Q_INVOKABLE void sample() {
        const QString battery = "/sys/class/power_supply/BAT0/";
        const auto status = read(battery + "status");
        title = status == "Charging" ? "电池充电" : status == "Discharging" ? "电池放电" : "电池功率";
        bool ok;
        double flow = read(battery + "power_now").toDouble(&ok);
        if (ok) flow = std::abs(flow) / 1e6;
        else {
            const double current = read(battery + "current_now").toDouble(&ok);
            flow = ok ? batteryWatts(read(battery + "voltage_now").toDouble(), current) : -1;
        }
        value = format(flow);
        ppt.clear();
        const QString base = "/sys/bus/pci/devices/0000:03:00.0/";
        if (read(base + "power_state") == "D0" && read(base + "power/runtime_status") == "active" && read(base + "vendor") == "0x1002") {
            const QDir hw(base + "hwmon");
            for (const auto &dir : hw.entryList({"hwmon*"}, QDir::Dirs)) {
                const QString path = hw.filePath(dir) + "/";
                if (read(path + "power1_label") != "PPT") continue;
                double raw = read(path + "power1_average").toDouble(&ok);
                if (ok) ppt = format(raw / 1e6);
            }
        }
        Q_EMIT changed();
    }
Q_SIGNALS:
    void changed();
};

class Plugin : public QQmlExtensionPlugin {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
public:
    void registerTypes(const char *uri) override {
        qmlRegisterType<GpuController>(uri, 1, 0, "GpuController");
        qmlRegisterType<PowerMeter>(uri, 1, 0, "PowerMeter");
    }
};
#include "controller.moc"
