#pragma once

#include "ui_squash_config.h"
#include <KCModule>

namespace KWin
{

class SquashEffectConfig : public KCModule
{
    Q_OBJECT

public:
    explicit SquashEffectConfig(QObject *parent, const KPluginMetaData &data);
    ~SquashEffectConfig() override;

    void save() override;

private:
    ::Ui::SquashEffectConfig ui;
};

} // namespace KWin
