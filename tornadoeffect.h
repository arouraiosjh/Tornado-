#pragma once

#include <kwin/effect/offscreeneffect.h>
#include <kwin/effect/effectwindow.h>
#include <QElapsedTimer>
#include <QHash>
#include <QList>

namespace KWin
{

class TornadoEffect : public OffscreenEffect
{
    Q_OBJECT

public:
    TornadoEffect();
    ~TornadoEffect() override;

    void reconfigure(ReconfigureFlags flags) override;
    void prePaintScreen(ScreenPrePaintData &data) override;
    void prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data) override;
    void postPaintScreen() override;
    bool isActive() const override;

    static bool supported();

protected:
    void apply(EffectWindow *window, int mask, WindowPaintData &data, WindowQuadList &quads) override;

private Q_SLOTS:
    void slotWindowAdded(EffectWindow *w);
    void slotWindowMinimizedChanged(EffectWindow *w);
    void slotWindowDeleted(EffectWindow *w);

private:
    void cleanupAnimation(EffectWindow *w);

    struct AnimationData {
        bool unminimize = false;
        qreal progress = 0.0;
        QElapsedTimer timer;
        EffectWindowVisibleRef visibleRef;
    };

    QHash<EffectWindow *, bool> m_minimizedState;
    QHash<EffectWindow *, AnimationData> m_animations;
    QList<EffectWindow *> m_pendingCleanup;
    qreal m_durationMs = 480.0;
    qreal m_rotations = 2.75;
    qreal m_swirlAmplitude = 75.0;
};

} // namespace KWin
