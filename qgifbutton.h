#ifndef QGIFBUTTON_H
#define QGIFBUTTON_H

#include <QAbstractButton>
#include <QPixmap>
#include <QString>
#include <QHash>
#include <array>

class QTimer;
class QMovie;
class QVariantAnimation;

class QGifButton : public QAbstractButton
{
    Q_OBJECT
    Q_PROPERTY(QString gifDefault READ gifDefault WRITE setGifDefault NOTIFY gifDefaultChanged FINAL)
    Q_PROPERTY(QString gifHover   READ gifHover   WRITE setGifHover   NOTIFY gifHoverChanged   FINAL)
    Q_PROPERTY(QString gifPressed READ gifPressed WRITE setGifPressed NOTIFY gifPressedChanged FINAL)
    Q_PROPERTY(QString gifActive  READ gifActive  WRITE setGifActive  NOTIFY gifActiveChanged  FINAL)
    Q_PROPERTY(int  interval      READ interval   WRITE setInterval   NOTIFY intervalChanged   FINAL)
    Q_PROPERTY(int  idleLoops     READ idleLoops  WRITE setIdleLoops  NOTIFY idleLoopsChanged  FINAL)
    Q_PROPERTY(int  spacing       READ spacing    WRITE setSpacing    NOTIFY spacingChanged    FINAL)
    Q_PROPERTY(bool hoverOverActive READ hoverOverActive WRITE setHoverOverActive NOTIFY hoverOverActiveChanged FINAL)
    Q_PROPERTY(int  transitionDuration READ transitionDuration WRITE setTransitionDuration NOTIFY transitionDurationChanged FINAL)
    Q_PROPERTY(qreal transitionScale   READ transitionScale   WRITE setTransitionScale   NOTIFY transitionScaleChanged   FINAL)
    Q_PROPERTY(State state        READ state                          NOTIFY stateChanged      FINAL)

public:
    enum class State { Default, Hover, Pressed, Active };
    Q_ENUM(State)
    static constexpr int StateCount = 4;

    explicit QGifButton(QWidget *parent = nullptr);
    ~QGifButton() override;

    QString gifDefault() const;
    void setGifDefault(const QString &path);
    QString gifHover() const;
    void setGifHover(const QString &path);
    QString gifPressed() const;
    void setGifPressed(const QString &path);
    QString gifActive() const;
    void setGifActive(const QString &path);

    // Общий доступ по состоянию (используется плагином Designer)
    QString gifPath(State state) const;
    void setGifPath(State state, const QString &path);
    static QString gifPropertyName(State state);

    int interval() const;                 // мс на кадр
    void setInterval(int ms);

    int idleLoops() const;                // кругов Default: -1 бесконечно, 0 статичный кадр
    void setIdleLoops(int loops);

    int spacing() const;                  // зазор между иконкой и текстом
    void setSpacing(int px);

    bool hoverOverActive() const;         // показывать Hover даже когда checked
    void setHoverOverActive(bool on);

    int transitionDuration() const;       // мс на кроссфейд состояний, 0 — выключен
    void setTransitionDuration(int ms);

    qreal transitionScale() const;        // 0 — только прозрачность, 0.15 — лёгкий зум
    void setTransitionScale(qreal scale);

    State state() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public slots:
    // loops: -1 бесконечно, N > 0 = N кругов и заморозка, 0 = статичный кадр
    void startAnimated(QGifButton::State state, int loops = -1);
    void stopAnimated();

signals:
    void gifDefaultChanged();
    void gifHoverChanged();
    void gifPressedChanged();
    void gifActiveChanged();
    void intervalChanged();
    void idleLoopsChanged();
    void spacingChanged();
    void hoverOverActiveChanged();
    void transitionDurationChanged();
    void transitionScaleChanged();
    void stateChanged(QGifButton::State state);

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private slots:
    void onPressed();
    void onReleased();
    void onToggled(bool checked);
    void onAnimated();

private:
    void init();
    void reloadMovie(State state);
    void applyState(bool playDefault = true);
    QMovie *movieForState(State state) const;
    QPixmap currentFrame() const;
    QPixmap compositeFrame() const;
    QPixmap dimmedPixmap(const QPixmap &src) const;

    bool isStyled() const;
    QRect contentRect(const QRect &r) const;

    QTimer *m_timerAnimated = nullptr;
    QVariantAnimation *m_transition = nullptr;

    std::array<QString, StateCount> m_gifPath;
    std::array<QMovie *, StateCount> m_movies{};

    QMovie *m_currentMovie = nullptr;
    State m_state = State::Default;

    int   m_interval  = 25;
    int   m_idleLoops = 2;
    int   m_spacing   = 6;
    bool  m_hoverOverActive = true;
    int   m_transitionDuration = 180;
    qreal m_transitionScale    = 0.0;

    int m_loops = -1;      // сколько кругов осталось проиграть
    int m_frame = 0;       // общая фаза для всех GIF

    QPixmap m_prevFrame;   // снимок предыдущего состояния для кроссфейда
    qreal   m_progress = 1.0;

    mutable QHash<qint64, QPixmap> m_dimmedCache;
};

#endif // QGIFBUTTON_H