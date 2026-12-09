#include "tornadoeffect.h"

namespace KWin
{

KWIN_EFFECT_FACTORY_SUPPORTED(TornadoEffect,
                              "metadata.json",
                              return TornadoEffect::supported();)

} // namespace KWin

#include "main.moc"
