// SPDX-License-Identifier: GPL-2.0-or-later
#include <KQuickConfigModule>
#include <KPluginFactory>

class T2GpuModule : public KQuickConfigModule {
    Q_OBJECT
public:
    T2GpuModule(QObject *parent, const KPluginMetaData &data)
        : KQuickConfigModule(parent, data)
    {
        setButtons(NoAdditionalButton);
        setSupportsInstantApply(true);
    }
};
K_PLUGIN_CLASS_WITH_JSON(T2GpuModule, "kcm_t2gpu.json")
#include "kcm_t2gpu.moc"
