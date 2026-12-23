#include "squash.h"

namespace KWin
{

KWIN_EFFECT_FACTORY_SUPPORTED(SquashEffect,
                              "metadata.json",
                              return SquashEffect::supported();)

} // namespace KWin

#include "main.moc"
