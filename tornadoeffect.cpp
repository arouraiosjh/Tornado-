#include "tornadoeffect.h"

#include <kwin/effect/effecthandler.h>
#include <KConfigGroup>
#include <KSharedConfig>
#include <QtMath>
#include <algorithm>
#include <chrono>
#include <cmath>

namespace KWin
{

TornadoEffect::TornadoEffect()
{
    reconfigure(ReconfigureAll);

    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        slotWindowAdded(w);
    }

    connect(effects, &EffectsHandler::windowAdded, this, &TornadoEffect::slotWindowAdded);
    connect(effects, &EffectsHandler::windowDeleted, this, &TornadoEffect::slotWindowDeleted);
}

TornadoEffect::~TornadoEffect()
{
    m_pendingCleanup.clear();
    const auto keys = m_animations.keys();
    for (EffectWindow *w : keys) {
        cleanupAnimation(w);
    }
    m_minimizedState.clear();
}

bool TornadoEffect::supported()
{
    return OffscreenEffect::supported();
}

bool TornadoEffect::isActive() const
{
    return !m_animations.isEmpty();
}

void TornadoEffect::reconfigure(ReconfigureFlags flags)
{
    Q_UNUSED(flags)
    KConfigGroup conf = KSharedConfig::openConfig(QStringLiteral("kwinrc"))
                            ->group(QStringLiteral("Effect-kwin6_effect_tornado_minimize"));

    const int rawDuration = conf.readEntry(QStringLiteral("Duration"), 420);
    m_rotations = conf.readEntry(QStringLiteral("Rotations"), 2.6);
    m_swirlAmplitude = conf.readEntry(QStringLiteral("SwirlAmplitude"), 85.0);

    const auto duration = animationTime(std::chrono::milliseconds(rawDuration));
    m_durationMs = static_cast<qreal>(duration.count());
}

void TornadoEffect::slotWindowAdded(EffectWindow *w)
{
    if (!w) {
        return;
    }
    m_minimizedState.insert(w, w->isMinimized());
    connect(w, &EffectWindow::minimizedChanged, this, &TornadoEffect::slotWindowMinimizedChanged, Qt::UniqueConnection);
}

void TornadoEffect::cleanupAnimation(EffectWindow *w)
{
    if (!m_animations.contains(w)) {
        return;
    }
    m_animations.remove(w);
    unredirect(w);
    w->setData(WindowMinimizedGrabRole, QVariant());
    w->setData(WindowUnminimizedGrabRole, QVariant());
}

void TornadoEffect::slotWindowMinimizedChanged(EffectWindow *w)
{
    if (!w || w->isDesktop() || w->isDock() || w->isPopupWindow()) {
        return;
    }

    const bool nowMinimized = w->isMinimized();
    const bool prevMinimized = m_minimizedState.value(w, nowMinimized);
    if (nowMinimized == prevMinimized) {
        return;
    }
    m_minimizedState.insert(w, nowMinimized);

    const bool unminimize = !nowMinimized;
    const int grabRole = unminimize ? WindowUnminimizedGrabRole : WindowMinimizedGrabRole;

    const QVariant existingGrab = w->data(grabRole);
    if (existingGrab.isValid() && existingGrab.value<void *>() != static_cast<void *>(this)) {
        return;
    }

    m_pendingCleanup.removeAll(w);

    const bool alreadyAnimating = m_animations.contains(w);
    AnimationData &anim = m_animations[w];
    anim.unminimize = unminimize;
    anim.progress = 0.0;
    anim.timer.start();

    if (!alreadyAnimating) {
        anim.visibleRef = EffectWindowVisibleRef(w, EffectWindow::PAINT_DISABLED_BY_MINIMIZE);
        redirect(w);
    }

    w->setData(grabRole, QVariant::fromValue(static_cast<void *>(this)));
    w->addRepaintFull();
    effects->addRepaintFull();
}

void TornadoEffect::slotWindowDeleted(EffectWindow *w)
{
    m_minimizedState.remove(w);
    m_pendingCleanup.removeAll(w);
    cleanupAnimation(w);
}

void TornadoEffect::prePaintScreen(ScreenPrePaintData &data)
{
    if (!m_animations.isEmpty()) {
        data.mask |= PAINT_SCREEN_WITH_TRANSFORMED_WINDOWS;

        for (auto it = m_animations.begin(); it != m_animations.end(); ++it) {
            AnimationData &anim = it.value();
            if (m_durationMs > 0.0) {
                anim.progress = std::min(1.0, static_cast<qreal>(anim.timer.elapsed()) / m_durationMs);
            } else {
                anim.progress = 1.0;
            }

            if (anim.progress >= 1.0 && !m_pendingCleanup.contains(it.key())) {
                m_pendingCleanup.append(it.key());
            }
        }
    }

    effects->prePaintScreen(data);
}

void TornadoEffect::prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data)
{
    if (m_animations.contains(w)) {
        data.setTransformed();
    }

    effects->prePaintWindow(view, w, data);
}

void TornadoEffect::apply(EffectWindow *w, int mask, WindowPaintData &data, WindowQuadList &quads)
{
    Q_UNUSED(mask)

    auto it = m_animations.constFind(w);
    if (it == m_animations.constEnd()) {
        return;
    }

    const AnimationData &anim = it.value();
    const qreal clampedProgress = std::clamp(anim.progress, 0.0, 1.0);
    if (clampedProgress >= 1.0) {
        return;
    }

    if (!anim.unminimize && !w->isMinimized()) {
        return;
    }
    if (anim.unminimize && w->isMinimized()) {
        return;
    }

    const QRectF winGeo = w->frameGeometry();
    if (winGeo.width() <= 1.0 || winGeo.height() <= 1.0) {
        return;
    }

    QRectF iconGeo = w->iconGeometry();
    if (!iconGeo.isValid() || iconGeo.width() <= 0.0 || iconGeo.height() <= 0.0) {
        const QRect screen = effects->virtualScreenGeometry();
        iconGeo = QRectF(screen.x() + screen.width() * 0.5 - 8.0,
                         screen.y() + screen.height() - 8.0,
                         16.0, 16.0);
    }

    // 0 = κανονικό παράθυρο, 1 = απορροφημένο στο εικονίδιο
    const qreal rawT = anim.unminimize ? (1.0 - clampedProgress) : clampedProgress;
    const qreal t = rawT * rawT * (3.0 - 2.0 * rawT);

    const int gridStep = 48;
    quads = quads.makeGrid(gridStep);

    const QPointF iconCenter = iconGeo.center();
    const QPointF winCenter = winGeo.center();
    const bool funnelDown = (iconCenter.y() >= winCenter.y());

    const qreal invW = 1.0 / winGeo.width();
    const qreal invH = 1.0 / winGeo.height();
    const qreal halfW = winGeo.width() * 0.5;
    const qreal totalAngle = m_rotations * 2.0 * M_PI;

    for (WindowQuad &quad : quads) {
        for (int i = 0; i < 4; ++i) {
            WindowVertex &v = quad[i];

            const qreal u = std::clamp(v.x() * invW, 0.0, 1.0);
            const qreal vNorm = std::clamp(v.y() * invH, 0.0, 1.0);

            // Φαρδύ στόμιο στην κορυφή (όταν funnelDown = true) και στένωση προς τα κάτω
            const qreal funnelPos = funnelDown ? (1.0 - vNorm) : vNorm;
            const qreal tipProximity = 1.0 - funnelPos;

            // Κωνικό προφίλ: φαρδύ εκεί που ξεκινά η δίνη, στενότερο προς το κάτω άκρο/εικονίδιο
            const qreal coneWidthFactor = 0.14 + 0.86 * std::pow(funnelPos, 1.35);

            // Συνολική μείωση μεγέθους καθώς προχωρά η ελαχιστοποίηση
            const qreal shrink = std::max(0.06, 1.0 - t * 0.92);

            // Πιο έντονη συστροφή όσο πλησιάζουμε στο κάτω στενό άκρο της δίνης
            const qreal vortexTwist = t * totalAngle * (0.45 + 0.75 * tipProximity);

            // Κυματοειδής άξονας ανεμοστρόβιλου
            const qreal spineWave = std::sin(t * M_PI) * std::sin(funnelPos * M_PI);
            const qreal axisX = winCenter.x()
                                + (iconCenter.x() - winCenter.x()) * std::pow(t, 1.15)
                                + std::cos(t * totalAngle * 0.75 + tipProximity * 3.0) * m_swirlAmplitude * spineWave;

            // Κατακόρυφη κάθοδος προς το εικονίδιο
            const qreal worldY = winGeo.y() + v.y();
            const qreal targetY = winGeo.y() + vNorm * winGeo.height() * (1.0 - t * 0.85)
                                  + (iconCenter.y() - winGeo.center().y()) * std::pow(t, 1.25);
            const qreal blendedY = worldY + (targetY - worldY) * std::min(1.0, t * 1.25);

            // Οριζόντια θέση σε σπειροειδή/κωνική τροχιά
            const qreal centeredX = (u - 0.5) * 2.0;
            const qreal radiusX = halfW * coneWidthFactor * shrink;
            const qreal angle = centeredX * (M_PI * 0.5) + vortexTwist;

            const qreal swirledX = std::cos(angle) * radiusX;
            const qreal depthZ = std::sin(angle);
            const qreal verticalCurlY = depthZ * radiusX * 0.22 * std::sin(t * M_PI);

            v.setX(axisX + swirledX - winGeo.x());
            v.setY(blendedY + verticalCurlY - winGeo.y());
        }
    }

    if (rawT > 0.78) {
        const qreal fade = std::clamp(1.0 - (rawT - 0.78) / 0.22, 0.0, 1.0);
        data.multiplyOpacity(fade);
    }
}

void TornadoEffect::postPaintScreen()
{
    if (!m_pendingCleanup.isEmpty()) {
        const auto toClean = m_pendingCleanup;
        m_pendingCleanup.clear();
        for (EffectWindow *w : toClean) {
            cleanupAnimation(w);
        }
    }

    if (!m_animations.isEmpty()) {
        effects->addRepaintFull();
    }

    effects->postPaintScreen();
}

} // namespace KWin
