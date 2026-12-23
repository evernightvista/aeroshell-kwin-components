#include "squash_config.h"

//#include "config-kwin.h"

// KConfigSkeleton
#include "squashconfig.h"

#include <klocalizedstring.h>
#include <KPluginFactory>
#include "kwineffects_interface.h"
#define KWIN_CONFIG "kwinrc"

namespace KWin
{

K_PLUGIN_CLASS(SquashEffectConfig)

SquashEffectConfig::SquashEffectConfig(QObject *parent, const KPluginMetaData &data)
    : KCModule(parent, data)
{
    KLocalizedString::setApplicationDomain("aeroshell-kwin-components");
    ui.setupUi(widget());
    SquashConfig::instance(KWIN_CONFIG);
    addConfig(SquashConfig::self(), widget());
}

SquashEffectConfig::~SquashEffectConfig()
{
}

void SquashEffectConfig::save()
{
    KCModule::save();
    OrgKdeKwinEffectsInterface interface(QStringLiteral("org.kde.KWin"),
                                         QStringLiteral("/Effects"),
                                         QDBusConnection::sessionBus());
    interface.reconfigureEffect(QStringLiteral("aerosquash"));
}

} // namespace KWin

#include "squash_config.moc"

#include "moc_squash_config.cpp"
