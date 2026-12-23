// own
#include "squash.h"

// KConfigSkeleton
#include "effect/effecthandler.h"
#include "scene/windowitem.h"
#include "squashconfig.h"

// Qt
#include <qmath.h>

#include <QMatrix4x4>
#include <QSet>
#include <cmath>
#define TRANSFORMATION_DATA 128
#define OPACITY_DATA 129

using namespace std::chrono_literals;

namespace KWin
{

static const QSet<QString> s_blacklist{
    QStringLiteral("ksmserver ksmserver"),
    QStringLiteral("ksmserver-logout-greeter ksmserver-logout-greeter"),
    QStringLiteral("ksplashqml ksplashqml"),
    QStringLiteral("aeroshell-splash aeroshell-splash"),
    QStringLiteral("polkit-kde-authentication-agent-1 polkit-kde-authentication-agent-1"),
    // Spectacle needs to be blacklisted in order to stay out of its own
    // screenshots.
    QStringLiteral("spectacle spectacle"), // x11
    QStringLiteral("spectacle org.kde.spectacle"), // wayland

    // authentication windows
    QStringLiteral("kdesu kdesu"),
    QStringLiteral("kdesudo kdesudo"),
    QStringLiteral("pinentry pinentry"),
    QStringLiteral("polkit-kde-authentication-agent-1 polkit-kde-authentication-agent-1"),
    QStringLiteral("uac-polkit-agent polkit-kde-authentication-agent-1"),
    QStringLiteral("polkit-kde-manager polkit-kde-manager"),

    // On Wayland, the resource name is filename of executable. It's empty for
    // authentication agents because KWayland can't get their executable paths.
    QStringLiteral(" org.kde.kdesu"),
    QStringLiteral(" org.kde.polkit-kde-authentication-agent-1"),

};

SquashEffect::SquashEffect()
{
    SquashConfig::instance(effects->config());
    reconfigure(ReconfigureAll);

    connect(effects, &EffectsHandler::windowAdded, this, &SquashEffect::windowAdded);
    connect(effects, &EffectsHandler::windowClosed, this, &SquashEffect::windowClosed);

    for (EffectWindow *w : effects->stackingOrder()) {
        trackMinimizedChanges(w);
    }
}

SquashEffect::~SquashEffect() = default;

void SquashEffect::reconfigure(ReconfigureFlags flags)
{
    Q_UNUSED(flags);
    SquashConfig::self()->read();
    m_duration = std::chrono::milliseconds(animationTime<SquashConfig>(220ms));

    m_params.yaw = SquashConfig::yaw();
    m_params.pitch = SquashConfig::pitch();
    m_params.roll = SquashConfig::roll();
    m_params.scaleShrink = SquashConfig::scaleShrink();
    m_params.minimizeScale = SquashConfig::minimizeScale();
    m_params.minimizeOpacity = SquashConfig::minimizeOpacity();
}

void SquashEffect::prePaintWindow(RenderView *view, EffectWindow *w,
                                  WindowPrePaintData &data)
{
    auto animationIt = m_animations.find(w);
    if (animationIt != m_animations.end()) {
        // Calculate the transform and opacity data before any painting actually
        // happens, before the next frame
        const auto t = std::max<float>(animationIt->second.timeLine.value(), 1.0 / 60.0);

        float opacity = 1.f;

        const QMatrix4x4 matrix = calculateTransform(
            w, minimizeTargetOf(w), animationIt->second.minimize, t, &opacity);
        w->setData(TRANSFORMATION_DATA, matrix);
        w->setData(OPACITY_DATA, opacity);
        // Advance timing after calculating the transform data, this way the
        // blur effect can actually catch up with the transformed window
        animationIt->second.timeLine.advance(view);
        data.setTransformed(); // Mark the window as transformed
    }
    effects->prePaintWindow(view, w, data);
}

QMatrix4x4 SquashEffect::makePerspective()
{
    const float depthInv = 1.f / 1.01f;
    QMatrix4x4 projection;
    projection(3, 2) = -depthInv;
    if (m_params.scaleShrink) {
        projection.scale(depthInv, depthInv, 1.f);
    }
    return projection;
}

// The following function is based on tetawaves' DWM 3D Transforms mod:
// https://gist.github.com/tetawaves/6eafaff6ce9c39ebc05d6e6787aec5ad#file-dwm-3d-experiment-wh-cpp-L796-L892.
QMatrix4x4 SquashEffect::calculateTransform(EffectWindow *rc, const QRectF &rcMinimize,
                                            bool minimize, float t, float *opacity)
{
    const QSizeF &rcSize = rc->size();
    const float width = rcSize.width();
    const float height = rcSize.height();

    const float v1 = minimize ? t : std::sqrt(1.f - t);
    const float cv = 1.f - v1;

    const float finalW = rcMinimize.width() * m_params.minimizeScale;
    const float finalH = finalW * (height / width);
    const float finalX = rcMinimize.left() + (finalW * .3f);
    const float finalY = rcMinimize.top() - finalH;

    const float curW = (1.f - v1) * width + v1 * finalW;
    const float curH = (1.f - v1) * height + v1 * finalH;
    const float curX = v1 * finalX;
    const float curY = v1 * finalY;

    *opacity = minimize ? cv * m_params.minimizeOpacity : cv;

    const float yaw = v1 * m_params.yaw;
    const float pitch = v1 * m_params.pitch;
    const float roll = v1 * m_params.roll;

    const float camX = width / 2.0f, camY = height / 2.0f;

    QMatrix4x4 matrix;
    // Offset, moving it closer to the taskbar.
    matrix.translate(curX, curY, 0.f);
    // Camera, producing warp via perspective.
    matrix.translate(camX, camY, 0.f);
    matrix *= makePerspective();
    matrix.scale(1.f, 1.f, -1.f);
    matrix.translate(-camX, -camY, 0.f);
    // Model, creating depth via pitch, yaw, and roll.
    matrix.scale(curW, curH, 1.f);
    matrix.translate(0.f, 1.f, 0.f);
    matrix.rotate(yaw, 0.f, 1.f, 0.f);
    matrix.rotate(pitch, 1.f, 0.f, 0.f);
    matrix.rotate(roll, 0.f, 0.f, 1.f);
    matrix.translate(0.f, -1.f, 0.f);
    matrix.scale(1.f / width, 1.f / height, 1.f);
    return matrix;
}

void SquashEffect::apply(EffectWindow *window, int mask, WindowPaintData &data,
                         WindowQuadList &quads)
{
    Q_UNUSED(mask);
    auto animationIt = m_animations.find(window);
    if (animationIt == m_animations.end()) {
        return;
    }
    // Since we already calculated the data before painting the window, we don't
    // have to calculate it again
    QMatrix4x4 matrix = window->data(TRANSFORMATION_DATA).value<QMatrix4x4>();
    auto newOpacity = window->data(OPACITY_DATA).value<float>();

    quads = quads.makeRegularGrid(20, 20);
    for (WindowQuad &quad : quads) {
        for (int i = 0; i < 4; ++i) {
            const QPointF transformed = matrix.map(QPointF(quad[i].x(), quad[i].y()));
            quad[i].setX(transformed.x());
            quad[i].setY(transformed.y());
        }
    }

    data.multiplyOpacity(newOpacity);
}

RectF SquashEffect::damagedAreaOf(EffectWindow *w) const
{
    const RectF expanded = w->expandedGeometry();
    const QRectF expandedLocal(expanded.topLeft() - w->frameGeometry().topLeft(), expanded.size());

    // Finds the bounding box of the transformed window.
    const RectF squashed =
        w->data(TRANSFORMATION_DATA)
            .value<QMatrix4x4>()
            .mapRect(expandedLocal)
            .translated(w->pos());

    return expanded.united(squashed).adjusted(-1.0, -1.0, 1.0, 1.0);
}

void SquashEffect::postPaintScreen()
{
    for (auto animationIt = m_animations.begin(); animationIt != m_animations.end();) {
        EffectWindow *w = animationIt->first;

        const RectF damaged = damagedAreaOf(w);

        if (animationIt->second.timeLine.done()) {
            // Clear the data in case the last frame gets stuck in a transformed
            // state, completing the animation
            w->setData(TRANSFORMATION_DATA, QVariant());
            w->setData(OPACITY_DATA, QVariant());
            unredirect(w);
            animationIt = m_animations.erase(animationIt);
        } else {
            ++animationIt;
        }

        effects->addRepaint(damaged);
    }

    effects->postPaintScreen();
}

bool SquashEffect::isActive() const
{
    return !m_animations.empty();
}

bool SquashEffect::supported()
{
    return effects->isOpenGLCompositing() && effects->animationsSupported();
}

void SquashEffect::trackMinimizedChanges(EffectWindow *w)
{
    connect(w, &EffectWindow::minimizedChanged, this,
            [this, w]() { windowMinimizedChanged(w); });
}

QRectF SquashEffect::minimizeTargetOf(EffectWindow *w) const
{
    const auto it = m_minimizeRects.find(w);
    if (it == m_minimizeRects.end()) {
        return {};
    }
    // Converts the geometry to be relative to the window's position, so
    // that the transform can be applied correctly.
    return it->second.translated(-w->pos());
}

void SquashEffect::windowMinimizedChanged(EffectWindow *w)
{
    if (effects->activeFullScreenEffect() || !isSquashWindow(w)) {
        return;
    }

    const bool minimize = w->isMinimized();

    RectF iconGeometry = w->iconGeometry();

    if (iconGeometry.width() <= 0.0 || iconGeometry.height() <= 0.0) {
        const auto cached = m_minimizeRects.find(w);
        if (cached == m_minimizeRects.end()) {
            return;
        }
        iconGeometry = cached->second;
    } else {
        m_minimizeRects[w] = iconGeometry;
    }

    SquashAnimation &animation = m_animations[w];

    const bool wasMinimize = animation.minimize;
    animation.minimize = minimize;

    animation.timeLine.setEasingCurve(QEasingCurve::Linear);
    animation.timeLine.setDirection(TimeLine::Forward);
    animation.timeLine.setDuration(m_duration);

    if (animation.timeLine.running()) {
        const qreal progress = animation.timeLine.value();
        const qreal shrink =
            wasMinimize ? progress : std::sqrt(std::max(0.0, 1.0 - progress));
        const qreal start = minimize ? shrink : 1.0 - shrink * shrink;

        animation.timeLine.setElapsed(std::chrono::milliseconds(
            std::lround(m_duration.count() * std::clamp(start, 0.0, 1.0))));
    } else {
        animation.timeLine.reset();
    }

    animation.visibleRef =
        EffectWindowVisibleRef(w, EffectWindow::PAINT_DISABLED_BY_MINIMIZE);

    redirect(w);
    effects->addRepaintFull();
}

void SquashEffect::windowAdded(EffectWindow *w)
{
    trackMinimizedChanges(w);
}

void SquashEffect::windowClosed(EffectWindow *w)
{
    m_minimizeRects.erase(w);

    const auto it = m_animations.find(w);
    if (it != m_animations.end()) {
        unredirect(w);
        w->setData(TRANSFORMATION_DATA, QVariant());
        w->setData(OPACITY_DATA, QVariant());
        m_animations.erase(it);
    }
}

bool SquashEffect::isSquashWindow(EffectWindow *w) const
{
    // We don't want to animate most of plasmashell's windows, yet, some
    // of them we want to, for example, Task Manager Settings window.
    // The problem is that all those window share single window class.
    // So, the only way to decide whether a window should be animated is
    // to use a heuristic: if a window has decoration, then it's most
    // likely a dialog or a settings window so we have to animate it.
    if (w->windowClass() == QLatin1String("plasmashell plasmashell")
        || w->windowClass() == QLatin1String("plasmashell org.kde.plasmashell")) {
        return w->hasDecoration();
    }

    if (s_blacklist.contains(w->windowClass())) {
        return false;
    }

    if (w->hasDecoration()) {
        return true;
    }

    // Don't animate combobox popups, tooltips, popup menus, etc.
    if (w->isPopupWindow()) {
        return false;
    }

    // Don't animate the outline and the screenlocker as it looks bad.
    if (w->isLockScreen() || w->isOutline()) {
        return false;
    }

    // Override-redirect windows are usually used for user interface
    // concepts that are not expected to be animated by this effect.
    if (w->isX11Client() && !w->isManaged()) {
        return false;
    }

    return w->isNormalWindow() || w->isDialog();
}

} // namespace KWin

#include "moc_squash.cpp"
