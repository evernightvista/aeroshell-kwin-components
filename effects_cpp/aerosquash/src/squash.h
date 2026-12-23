#pragma once

// kwineffects
#include "effect/effectwindow.h"
#include "effect/offscreeneffect.h"
#include "effect/timeline.h"
#include "scene/item.h"

namespace KWin
{

struct SquashAnimation
{
    EffectWindowVisibleRef visibleRef;
    TimeLine timeLine;
    bool minimize = true;
};

class SquashEffect : public OffscreenEffect
{
    Q_OBJECT

public:
    SquashEffect();
    ~SquashEffect() override;

    void reconfigure(ReconfigureFlags flags) override;
    void prePaintWindow(RenderView *view, EffectWindow *w,
                        WindowPrePaintData &data) override;
    void postPaintScreen() override;
    bool isActive() const override;
    int requestedEffectChainPosition() const override;

    static bool supported();

protected:
    void apply(EffectWindow *window, int mask, WindowPaintData &data,
               WindowQuadList &quads) override;

private Q_SLOTS:
    void windowAdded(EffectWindow *w);
    void windowClosed(EffectWindow *w);

private:
    RectF damagedAreaOf(EffectWindow *w) const;
    bool isSquashWindow(EffectWindow *w) const;
    void trackMinimizedChanges(EffectWindow *w);
    QRectF minimizeTargetOf(EffectWindow *w) const;
    void windowMinimizedChanged(EffectWindow *w);

    std::chrono::milliseconds m_duration;
    std::unordered_map<EffectWindow *, SquashAnimation> m_animations;
    // The task manager geometry of the last minimize, kept around so that a
    // restore can animate back to the button even after the panel dropped it.
    std::unordered_map<EffectWindow *, QRectF> m_minimizeRects;

    struct SquashParams
    {
        float yaw = -8.f;
        float pitch = -5.f;
        float roll = -1.f;
        bool scaleShrink = true;
        float minimizeScale = 0.6f;
        float minimizeOpacity = 0.85f;
    };

    QMatrix4x4 makePerspective();
    QMatrix4x4 calculateTransform(EffectWindow *rc, const QRectF &rcMinimize,
                                  bool minimize, float t, float *opacity);

    SquashParams m_params;
};

inline int SquashEffect::requestedEffectChainPosition() const
{
    return 21;
}

} // namespace KWin
