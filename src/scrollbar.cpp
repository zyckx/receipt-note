#include "scrollbar.h"
#include "flyout.h"
#include "themes.h"
#include "ui.h"
#include <QAbstractScrollArea>
#include <QApplication>
#include <QMouseEvent>
#include <QPlainTextEdit>
#include <QStyleOptionSlider>

namespace {
void showPart(QVariantAnimation &animation, bool show) {
    const auto direction = show ? QAbstractAnimation::Forward : QAbstractAnimation::Backward;
    animation.setDirection(direction);
    if (animation.state() != QAbstractAnimation::Running &&
        animation.currentTime() != (show ? animation.duration() : 0))
        animation.start();
}
} // namespace

FluentScrollBar::FluentScrollBar(QWidget *host) : QScrollBar(Qt::Vertical, host) {
    setObjectName("fluentScroll");
    setFixedWidth(14);
    setCursor(Qt::ArrowCursor);
    setStyleSheet("QScrollBar:vertical{width:14px;margin:0;border:0;background:transparent;}"
                  "QScrollBar::handle:vertical{min-height:24px;background:transparent;}"
                  "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;border:0;}");
    styleScrollMenu(this);
    host->setAttribute(Qt::WA_Hover);
    host->installEventFilter(this);
    for (auto *a : {&opacity, &expansion}) {
        a->setDuration(135);
        a->setStartValue(0.);
        a->setEndValue(1.);
        a->setEasingCurve(QEasingCurve::InOutCubic);
        connect(a, &QVariantAnimation::valueChanged, this, qOverload<>(&QWidget::update));
    }
    idle.setSingleShot(true);
    idle.setInterval(800);
    connect(&idle, &QTimer::timeout, this, [this] {
        if (!underMouse() && !isSliderDown())
            showPart(opacity, false);
    });
    scroll.setDuration(150);
    scroll.setEasingCurve(QEasingCurve::OutCubic);
    connect(&scroll, &QVariantAnimation::valueChanged, this, [this](QVariant v) { setValue(v.toInt()); });
    connect(this, &QScrollBar::valueChanged, this, [this](int position) {
        if (position != scroll.currentValue().toInt())
            scroll.stop();
        reveal();
    });
    connect(this, &QScrollBar::rangeChanged, &scroll, &QVariantAnimation::stop);
    connect(this, &QScrollBar::actionTriggered, &scroll, &QVariantAnimation::stop);
    connect(this, &QScrollBar::sliderPressed, this, [this] { showPart(expansion, true); });
    connect(this, &QScrollBar::sliderReleased, this, [this] {
        showPart(expansion, underMouse());
        reveal();
    });
}

FluentScrollBar *FluentScrollBar::install(QAbstractScrollArea *area, QColor ink) {
    auto *bar = new FluentScrollBar(area);
    bar->lineUnits = qobject_cast<QPlainTextEdit *>(area) != nullptr;
    bar->setInk(ink);
    area->setVerticalScrollBar(bar);
    area->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    return bar;
}

void FluentScrollBar::setInk(QColor color) {
    setAccessibleName(label("垂直滚动条"));
    ink = color;
    update();
}

void FluentScrollBar::setPaper(const QRect &page, int maximum, int position, const QString &theme) {
    if (maximum != this->maximum() || position != value())
        scroll.stop();
    const QSignalBlocker block(this);
    QColor color(0x473f37);
    for (const auto &paper : Paper::themes)
        if (theme == QLatin1String(paper.id) && paper.ink) {
            color = QColor(paper.ink);
            break;
        }
    setInk(color);
    setGeometry(page.right() - 11, page.top() + 6, 14, page.height() - 12);
    setSingleStep(20);
    setPageStep(page.height());
    setRange(0, maximum);
    setValue(position);
    setVisible(maximum > 0);
}

void FluentScrollBar::reveal() {
    if (isVisible() && maximum() > minimum()) {
        showPart(opacity, true);
        idle.start();
    }
}

bool FluentScrollBar::eventFilter(QObject *watched, QEvent *e) {
    if (e->type() == QEvent::Enter || e->type() == QEvent::HoverMove)
        reveal();
    else if (e->type() == QEvent::Leave && isVisible())
        idle.start();
    return QScrollBar::eventFilter(watched, e);
}

void FluentScrollBar::enterEvent(QEnterEvent *e) {
    QScrollBar::enterEvent(e);
    reveal();
    showPart(expansion, true);
}

void FluentScrollBar::leaveEvent(QEvent *e) {
    QScrollBar::leaveEvent(e);
    if (!isSliderDown())
        showPart(expansion, false);
    idle.start();
}

void FluentScrollBar::hideEvent(QHideEvent *e) {
    scroll.stop();
    idle.stop();
    remainder = 0;
    for (auto *a : {&opacity, &expansion}) {
        a->stop();
        a->setCurrentTime(0);
    }
    QScrollBar::hideEvent(e);
}

void FluentScrollBar::mousePressEvent(QMouseEvent *e) {
    scroll.stop();
    reveal();
    QScrollBar::mousePressEvent(e);
}

void FluentScrollBar::wheelEvent(QWheelEvent *e) {
    const int pixels = e->pixelDelta().y();
    const int angle = e->angleDelta().y();
    if ((!pixels && !angle) || maximum() == minimum() || isSliderDown()) {
        e->ignore();
        return;
    }
    reveal();
    const auto step = qMin(pageStep(), QApplication::wheelScrollLines() * (lineUnits ? 1 : 20));
    const qreal delta = pixels ? qreal(pixels) / (lineUnits ? fontMetrics().lineSpacing() : 1)
                               : angle / 120. * step;
    const bool precise = pixels || e->phase() != Qt::NoScrollPhase || angle % 120;
    int from = value();
    if (!precise && scroll.state() == QAbstractAnimation::Running) {
        const int target = scroll.endValue().toInt();
        if ((target - from) * delta < 0)
            from = target;
    }
    scroll.stop();
    if (!precise || e->phase() == Qt::ScrollBegin || delta * remainder < 0)
        remainder = 0;
    remainder += delta;
    const int amount = int(remainder);
    remainder -= amount;
    const int to = qBound(minimum(), from - amount, maximum());
    if (precise) {
        setValue(to);
    } else if (to != value()) {
        const QSignalBlocker block(&scroll);
        scroll.setCurrentTime(0);
        scroll.setStartValue(value());
        scroll.setEndValue(to);
        scroll.start();
    }
    e->accept();
}

void FluentScrollBar::paintEvent(QPaintEvent *) {
    QPainter p(this);
    // A layered Windows window passes clicks through fully transparent pixels.
    p.fillRect(rect(), QColor(0, 0, 0, 1));
    const auto alpha = opacity.currentValue().toReal();
    if (alpha <= 0 || maximum() == minimum())
        return;
    QStyleOptionSlider opt;
    initStyleOption(&opt);
    const auto handle = style()->subControlRect(QStyle::CC_ScrollBar, &opt, QStyle::SC_ScrollBarSlider, this);
    const auto hot = expansion.currentValue().toReal();
    const auto w = 3. + hot * 5.;
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(ink);
    p.setOpacity(alpha * hot * .095);
    p.drawRoundedRect(QRectF(1, 0, 12, height()), 6, 6);
    p.setOpacity(alpha * (isSliderDown() ? .92 : .51 + .23 * hot));
    if (!lineUnits && ink.lightness() > 165)
        p.setPen(QPen(QColor(12, 12, 15, 75), .8));
    p.drawRoundedRect(QRectF((width() - w) / 2., handle.y(), w, handle.height()), w / 2, w / 2);
}
