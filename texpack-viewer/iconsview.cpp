#include "iconsview.h"

#include <QPainter>
#include <QMouseEvent>
#include <QFontMetrics>

static QBrush checkerBrush()
{
    static QPixmap px;
    if (px.isNull()) {
        px = QPixmap(16, 16);
        QPainter p(&px);
        p.fillRect(0, 0, 16, 16, Qt::white);
        p.fillRect(0, 0,  8,  8, QColor(193, 193, 193));
        p.fillRect(8, 8,  8,  8, QColor(193, 193, 193));
    }
    return QBrush(px);
}

IconsView::IconsView(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(kThumbH + kNameH + kPadding * 3);
    setAutoFillBackground(true);
}

int IconsView::itemWidth(int i) const
{
    return m_thumbs[i].isNull() ? kThumbH : m_thumbs[i].width();
}

void IconsView::setSprites(const QList<QImage> &sprites, const QStringList &names)
{
    m_thumbs.clear();
    m_names.clear();
    m_xOffsets.clear();
    m_selected = -1;

    int x = kPadding;
    for (int i = 0; i < sprites.size(); ++i) {
        m_xOffsets.append(x);

        const QImage &img = sprites[i];
        QPixmap px;
        if (!img.isNull()) {
            QImage thumb = (img.width() <= kThumbH && img.height() <= kThumbH)
                ? img
                : img.scaled(kThumbH, kThumbH, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            px = QPixmap::fromImage(thumb);
        }
        m_thumbs.append(px);
        m_names.append(i < names.size() ? names[i] : QString());

        x += itemWidth(i) + kPadding;
    }

    updateGeometry();
    update();
}

void IconsView::setSelected(int index)
{
    if (m_selected == index)
        return;
    m_selected = index;
    update();
}

QSize IconsView::sizeHint() const
{
    if (m_xOffsets.isEmpty())
        return QSize(100, kThumbH + kNameH + kPadding * 3);
    int last  = m_xOffsets.size() - 1;
    int total = m_xOffsets[last] + itemWidth(last) + kPadding;
    return QSize(total, kThumbH + kNameH + kPadding * 3);
}

void IconsView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    QFontMetrics fm(p.font());

    for (int i = 0; i < m_thumbs.size(); ++i) {
        const QPixmap &px = m_thumbs[i];
        const int x  = m_xOffsets[i];
        const int iw = itemWidth(i);
        const int ih = px.isNull() ? kThumbH : px.height();
        const int ty = kPadding + (kThumbH - ih) / 2;

        const bool sel = (i == m_selected);

        // Highlight background
        if (sel) {
            p.setPen(QPen(QColor(255, 128, 0), 2));
            p.setBrush(QColor(255, 160, 0, 70));
            p.drawRoundedRect(x - 3, kPadding - 3, iw + 6, kThumbH + 6, 3, 3);
        }

        if (!px.isNull()) {
            p.fillRect(x, ty, px.width(), px.height(), checkerBrush());
            p.drawPixmap(x, ty, px);
        } else {
            p.setPen(Qt::gray);
            p.setBrush(Qt::NoBrush);
            p.drawRect(x, ty, iw - 1, kThumbH - 1);
        }

        // Name label below thumbnail
        if (!m_names[i].isEmpty()) {
            const QString elided = fm.elidedText(m_names[i], Qt::ElideRight, iw);
            const int ny = kPadding + kThumbH + kPadding / 2;
            p.setPen(sel ? QColor(200, 80, 0) : Qt::black);
            p.drawText(x, ny, iw, kNameH, Qt::AlignHCenter | Qt::AlignTop, elided);
        }
    }
}

void IconsView::mousePressEvent(QMouseEvent *e)
{
    int idx = indexAt((int)e->position().x());
    if (idx >= 0) {
        setSelected(idx);
        emit spriteClicked(idx);
    }
}

int IconsView::indexAt(int x) const
{
    for (int i = m_xOffsets.size() - 1; i >= 0; --i) {
        if (x >= m_xOffsets[i])
            return i;
    }
    return -1;
}
