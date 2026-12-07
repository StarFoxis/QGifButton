#include "qgifbutton.h"

#include <QApplication>
#include <QTimer>
#include <QMovie>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QPainter>
#include <QStyle>
#include <QStyleOption>
#include <QStyleOptionButton>
#include <QImageReader>
#include <QEnterEvent>
#include <QEvent>
#include <QColor>
#include <QDebug>

namespace {
inline int idx(QGifButton::State s) { return static_cast<int>(s); }

const QString kDefaultPaths[QGifButton::StateCount] = {
    QStringLiteral(":/icons/indicator_default.gif"),
    QStringLiteral(":/icons/indicator_hover.gif"),
    QStringLiteral(":/icons/indicator_pressed.gif"),
    QStringLiteral(":/icons/indicator_active.gif")
};
} // namespace

QGifButton::QGifButton(QWidget *parent)
    : QAbstractButton(parent)
{
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    setIconSize(QSize(48, 48));
    setAttribute(Qt::WA_Hover, true);

    for (int i = 0; i < StateCount; ++i)
        m_gifPath[i] = kDefaultPaths[i];

    init();
}

QGifButton::~QGifButton() = default;

// ------------------------------- свойства ------------------------------------

QString QGifButton::gifDefault() const { return m_gifPath[idx(State::Default)]; }
QString QGifButton::gifHover()   const { return m_gifPath[idx(State::Hover)]; }
QString QGifButton::gifPressed() const { return m_gifPath[idx(State::Pressed)]; }
QString QGifButton::gifActive()  const { return m_gifPath[idx(State::Active)]; }

QString QGifButton::gifPath(State state) const { return m_gifPath[idx(state)]; }

QString QGifButton::gifPropertyName(State state)
{
    switch (state) {
    case State::Default: return QStringLiteral("gifDefault");
    case State::Hover:   return QStringLiteral("gifHover");
    case State::Pressed: return QStringLiteral("gifPressed");
    case State::Active:  return QStringLiteral("gifActive");
    }
    return QString();
}

void QGifButton::setGifPath(State state, const QString &path)
{
    const int i = idx(state);
    if (m_gifPath[i] == path)
        return;

    m_gifPath[i] = path;
    reloadMovie(state);
    update();

    switch (state) {
    case State::Default: emit gifDefaultChanged(); break;
    case State::Hover:   emit gifHoverChanged();   break;
    case State::Pressed: emit gifPressedChanged(); break;
    case State::Active:  emit gifActiveChanged();  break;
    }
}

void QGifButton::setGifDefault(const QString &path) { setGifPath(State::Default, path); }
void QGifButton::setGifHover(const QString &path)   { setGifPath(State::Hover, path); }
void QGifButton::setGifPressed(const QString &path) { setGifPath(State::Pressed, path); }
void QGifButton::setGifActive(const QString &path)  { setGifPath(State::Active, path); }

int QGifButton::interval() const { return m_interval; }

void QGifButton::setInterval(int ms)
{
    ms = qBound(1, ms, 10000);
    if (m_interval == ms)
        return;
    m_interval = ms;
    if (m_timerAnimated)
        m_timerAnimated->setInterval(m_interval);
    emit intervalChanged();
}

int QGifButton::idleLoops() const { return m_idleLoops; }

void QGifButton::setIdleLoops(int loops)
{
    loops = qMax(-1, loops);
    if (m_idleLoops == loops)
        return;
    m_idleLoops = loops;
    emit idleLoopsChanged();
    if (m_state == State::Default)
        applyState();
}

int QGifButton::spacing() const { return m_spacing; }

void QGifButton::setSpacing(int px)
{
    px = qBound(0, px, 100);
    if (m_spacing == px)
        return;
    m_spacing = px;
    updateGeometry();
    update();
    emit spacingChanged();
}

bool QGifButton::hoverOverActive() const { return m_hoverOverActive; }

void QGifButton::setHoverOverActive(bool on)
{
    if (m_hoverOverActive == on)
        return;
    m_hoverOverActive = on;
    emit hoverOverActiveChanged();
    applyState();
}

int QGifButton::transitionDuration() const { return m_transitionDuration; }

void QGifButton::setTransitionDuration(int ms)
{
    ms = qBound(0, ms, 2000);
    if (m_transitionDuration == ms)
        return;
    m_transitionDuration = ms;
    emit transitionDurationChanged();

    if (ms == 0) {
        if (m_transition) m_transition->stop();
        m_prevFrame = QPixmap();
        m_progress = 1.0;
        update();
    }
}

qreal QGifButton::transitionScale() const { return m_transitionScale; }

void QGifButton::setTransitionScale(qreal scale)
{
    scale = qBound(0.0, scale, 0.5);
    if (qFuzzyCompare(m_transitionScale, scale))
        return;
    m_transitionScale = scale;
    emit transitionScaleChanged();
    update();
}

QGifButton::State QGifButton::state() const { return m_state; }

// ------------------------------- инициализация -------------------------------

void QGifButton::init()
{
    if (!QImageReader::supportedImageFormats().contains(QByteArrayLiteral("gif")))
        qWarning("QGifButton: нет плагина формата GIF (plugins/imageformats/qgif) — анимации не будет");

    m_timerAnimated = new QTimer(this);
    m_timerAnimated->setTimerType(Qt::PreciseTimer);
    m_timerAnimated->setInterval(m_interval);
    connect(m_timerAnimated, &QTimer::timeout, this, &QGifButton::onAnimated);

    // Кроссфейд между состояниями
    m_transition = new QVariantAnimation(this);
    m_transition->setStartValue(0.0);
    m_transition->setEndValue(1.0);
    m_transition->setDuration(m_transitionDuration);
    m_transition->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_transition, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_progress = value.toReal();
        update();
    });
    connect(m_transition, &QVariantAnimation::finished, this, [this] {
        m_progress = 1.0;
        m_prevFrame = QPixmap();
        update();
    });

    for (int i = 0; i < StateCount; ++i)
        reloadMovie(static_cast<State>(i));

    connect(this, &QAbstractButton::pressed,  this, &QGifButton::onPressed);
    connect(this, &QAbstractButton::released, this, &QGifButton::onReleased);
    connect(this, &QAbstractButton::toggled,  this, &QGifButton::onToggled);

    m_state = State::Default;
    m_currentMovie = movieForState(m_state);
    m_frame = 0;
}

void QGifButton::reloadMovie(State state)
{
    const int i = idx(state);

    if (m_movies[i]) {
        if (m_currentMovie == m_movies[i])
            m_currentMovie = nullptr;
        m_movies[i]->stop();
        m_movies[i]->deleteLater();
        m_movies[i] = nullptr;
    }
    m_dimmedCache.clear();
    m_prevFrame = QPixmap();
    m_progress = 1.0;

    if (m_gifPath[i].isEmpty())
        return;

    auto *movie = new QMovie(m_gifPath[i], QByteArray(), this);
    movie->setCacheMode(QMovie::CacheAll);

    if (!movie->isValid()) {
        qWarning() << "QGifButton: не удалось открыть GIF" << m_gifPath[i]
                   << movie->lastErrorString();
        movie->deleteLater();
        return;
    }

    movie->jumpToFrame(0);
    m_movies[i] = movie;

    if (m_state == state) {
        m_currentMovie = movie;
        m_frame = qMax(0, movie->currentFrameNumber());
        update();
    }
}

QMovie *QGifButton::movieForState(State state) const
{
    return m_movies[idx(state)];
}

QPixmap QGifButton::currentFrame() const
{
    if (m_currentMovie && m_currentMovie->isValid())
        return m_currentMovie->currentPixmap();
    return QPixmap();
}

QPixmap QGifButton::compositeFrame() const
{
    const QPixmap cur = currentFrame();
    if (m_prevFrame.isNull() || m_progress >= 1.0)
        return cur;
    if (cur.isNull())
        return m_prevFrame;

    QPixmap out(cur.size());
    out.setDevicePixelRatio(cur.devicePixelRatio());
    out.fill(Qt::transparent);

    const QRect r(QPoint(0, 0), cur.size() / cur.devicePixelRatio());
    QPainter p(&out);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    p.setOpacity(1.0 - m_progress);
    p.drawPixmap(r, m_prevFrame);
    p.setOpacity(m_progress);
    p.drawPixmap(r, cur);
    p.end();
    return out;
}

QPixmap QGifButton::dimmedPixmap(const QPixmap &src) const
{
    if (src.isNull())
        return src;

    const qint64 key = src.cacheKey();
    const auto it = m_dimmedCache.constFind(key);
    if (it != m_dimmedCache.constEnd())
        return it.value();

    QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const int a = qAlpha(line[x]);
            if (a == 0)
                continue;
            QColor c = QColor::fromRgba(line[x]);
            c.setHsv(c.hsvHue(),
                     int(c.hsvSaturation() * 0.30),
                     int(c.value() * 0.80),
                     a);
            line[x] = c.rgba();
        }
    }

    QPixmap out = QPixmap::fromImage(img);
    out.setDevicePixelRatio(src.devicePixelRatio());

    if (m_dimmedCache.size() > 8)
        m_dimmedCache.clear();
    m_dimmedCache.insert(key, out);
    return out;
}

// ------------------------------- анимация ------------------------------------

void QGifButton::startAnimated(State state, int loops)
{
    const State old = m_state;
    const bool changed = (old != state);

    // Снимок текущего изображения берём ДО переключения movie
    if (changed && m_transitionDuration > 0 && isVisible())
        m_prevFrame = compositeFrame();
    else if (changed)
        m_prevFrame = QPixmap();

    m_state = state;
    m_currentMovie = movieForState(state);
    m_loops = loops;

    if (m_currentMovie) {
        if (m_currentMovie->currentFrameNumber() != m_frame)
            m_currentMovie->jumpToFrame(m_frame);
        m_frame = qMax(0, m_currentMovie->currentFrameNumber());
    }

    const bool canPlay = m_currentMovie && m_currentMovie->isValid()
                         && m_loops != 0
                         && isEnabled() && isVisible();

    if (canPlay) {
        if (!m_timerAnimated->isActive())
            m_timerAnimated->start();
    } else {
        m_timerAnimated->stop();
    }

    if (changed) {
        if (!m_prevFrame.isNull() && m_transition) {
            m_progress = 0.0;
            m_transition->stop();
            m_transition->setDuration(m_transitionDuration);
            m_transition->start();
        } else {
            m_progress = 1.0;
        }
        emit stateChanged(m_state);
    }
    update();
}

void QGifButton::stopAnimated()
{
    m_timerAnimated->stop();
    m_loops = 0;
    update();
}

void QGifButton::onAnimated()
{
    if (!m_currentMovie || !m_currentMovie->isValid()) {
        m_timerAnimated->stop();
        return;
    }

    const int next = m_frame + 1;
    if (!m_currentMovie->jumpToFrame(next) || m_currentMovie->currentFrameNumber() != next) {
        m_currentMovie->jumpToFrame(0);
        if (m_loops > 0 && --m_loops == 0)
            m_timerAnimated->stop();          // отыграли нужное число кругов — заморозка
    }

    m_frame = qMax(0, m_currentMovie->currentFrameNumber());
    update();
}

void QGifButton::applyState(bool playDefault)
{
    if (!isEnabled()) { stopAnimated(); return; }
    if (isDown())     { startAnimated(State::Pressed); return; }
    if (m_hoverOverActive && underMouse()) { startAnimated(State::Hover); return; }
    if (isChecked())  { startAnimated(State::Active);  return; }
    if (underMouse()) { startAnimated(State::Hover);   return; }

    startAnimated(State::Default, playDefault ? m_idleLoops : 0);
}

void QGifButton::onPressed()
{
    if (isEnabled())
        startAnimated(State::Pressed);
}

void QGifButton::onReleased()
{
    applyState();
}

void QGifButton::onToggled(bool checked)
{
    Q_UNUSED(checked);
    applyState();
}

// ------------------------------- события -------------------------------------

void QGifButton::enterEvent(QEnterEvent *event)
{
    QAbstractButton::enterEvent(event);
    if (isEnabled() && !isDown() && (m_hoverOverActive || !isChecked()))
        startAnimated(State::Hover);
}

void QGifButton::leaveEvent(QEvent *event)
{
    QAbstractButton::leaveEvent(event);
    if (isDown())
        return;
    applyState();
}

void QGifButton::changeEvent(QEvent *event)
{
    QAbstractButton::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
        if (isEnabled()) applyState();
        else             stopAnimated();
        update();
        break;
    case QEvent::FontChange:
    case QEvent::StyleChange:
        updateGeometry();
        update();
        break;
    default:
        break;
    }
}

void QGifButton::showEvent(QShowEvent *event)
{
    QAbstractButton::showEvent(event);
    applyState(false);
}

void QGifButton::hideEvent(QHideEvent *event)
{
    m_timerAnimated->stop();
    if (m_transition)
        m_transition->stop();
    m_prevFrame = QPixmap();
    m_progress = 1.0;
    QAbstractButton::hideEvent(event);
}

// ------------------------------- стили (QSS) ---------------------------------

bool QGifButton::isStyled() const
{
    for (const QWidget *w = this; w != nullptr; w = w->parentWidget()) {
        if (!w->styleSheet().isEmpty())
            return true;
    }
    return qApp && !qApp->styleSheet().isEmpty();
}

QRect QGifButton::contentRect(const QRect &r) const
{
    if (!isStyled())
        return r;

    QStyleOptionButton opt;
    opt.initFrom(this);
    opt.rect = r;
    if (isChecked())  opt.state |= QStyle::State_On;
    if (isDown())     opt.state |= QStyle::State_Sunken;
    if (underMouse()) opt.state |= QStyle::State_MouseOver;

    const QRect inner = style()->subElementRect(QStyle::SE_PushButtonContents, &opt, this);
    if (!inner.isValid() || inner.isEmpty())
        return r;
    return inner.intersected(r);
}

// ------------------------------- отрисовка -----------------------------------

QSize QGifButton::sizeHint() const
{
    QSize base = iconSize().isValid() ? iconSize() : QSize(48, 48);

    if (!text().isEmpty()) {
        const QFontMetrics fm = fontMetrics();
        base = QSize(base.width() + m_spacing + fm.horizontalAdvance(text()),
                     qMax(base.height(), fm.height()));
    }

    if (isStyled()) {
        const QRect outer(QPoint(0, 0), base);
        const QRect inner = contentRect(outer);
        base += QSize(outer.width() - inner.width(), outer.height() - inner.height());
    }
    return base;
}

QSize QGifButton::minimumSizeHint() const
{
    return QSize(16, 16);
}

void QGifButton::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QStyleOptionButton opt;
    opt.initFrom(this);
    if (isChecked())  opt.state |= QStyle::State_On;
    if (isDown())     opt.state |= QStyle::State_Sunken;
    if (underMouse()) opt.state |= QStyle::State_MouseOver;
    opt.text = text();
    opt.iconSize = iconSize();

    style()->drawPrimitive(QStyle::PE_Widget, &opt, &painter, this);

    const QRect area = contentRect(rect());
    const QString label = text();

    if (!area.isEmpty()) {
        QRect imageArea = area;
        QRect textArea;
        if (!label.isEmpty()) {
            const int side = qMin(area.height(), area.width());
            imageArea = QRect(area.left(), area.top() + (area.height() - side) / 2, side, side);
            const int tx = area.left() + side + m_spacing;
            textArea = QRect(tx, area.top(), qMax(0, area.width() - side - m_spacing), area.height());
        }

        const QPixmap frame = currentFrame();
        const bool fading = !m_prevFrame.isNull() && m_progress < 1.0;

        if (!frame.isNull() || fading) {
            const QPixmap &ref = !frame.isNull() ? frame : m_prevFrame;
            QSize logical = ref.size() / ref.devicePixelRatio();
            logical.scale(imageArea.size(), Qt::KeepAspectRatio);
            QRect target(QPoint(0, 0), logical);
            target.moveCenter(imageArea.center());

            auto drawFrame = [&](const QPixmap &pm, qreal opacity, qreal scale) {
                if (pm.isNull() || opacity <= 0.0)
                    return;
                QRect r = target;
                if (!qFuzzyCompare(scale, 1.0)) {
                    r = QRect(QPoint(0, 0), QSize(qRound(target.width() * scale),
                                                  qRound(target.height() * scale)));
                    r.moveCenter(target.center());
                }
                painter.save();
                painter.setOpacity(opacity);
                painter.drawPixmap(r, isEnabled() ? pm : dimmedPixmap(pm));
                painter.restore();
            };

            if (fading) {
                const qreal k = m_transitionScale;
                drawFrame(m_prevFrame, 1.0 - m_progress, 1.0 - k * m_progress);
                drawFrame(frame,       m_progress,       1.0 - k * (1.0 - m_progress));
            } else {
                drawFrame(frame, 1.0, 1.0);
            }
        }

        if (!label.isEmpty() && textArea.width() > 0) {
            const QString elided = fontMetrics().elidedText(label, Qt::ElideRight, textArea.width());
            style()->drawItemText(&painter, textArea,
                                  Qt::AlignCenter | Qt::TextSingleLine,
                                  opt.palette, isEnabled(), elided, QPalette::ButtonText);
        }
    }

    if (hasFocus() && focusPolicy() != Qt::NoFocus) {
        QStyleOptionFocusRect focusOpt;
        focusOpt.initFrom(this);
        focusOpt.rect = rect().adjusted(0, 0, -1, -1);
        focusOpt.backgroundColor = palette().color(QPalette::Window);
        style()->drawPrimitive(QStyle::PE_FrameFocusRect, &focusOpt, &painter, this);
    }
}