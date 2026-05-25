#include "hullpreviewdialog.h"
#include "imageviewer.h"   // CatEntry

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QTableWidget>
#include <QHeaderView>
#include <QDialogButtonBox>
#include <QPainter>
#include <QWidget>
#include <QPolygonF>
#include <QVector>
#include <QTransform>

// ---------------------------------------------------------------------------
// HullCanvas — small widget that renders sprite + hull overlay
// ---------------------------------------------------------------------------
class HullCanvas : public QWidget
{
public:
    HullCanvas(const QImage &sprite,
               const QPolygonF &hullPoly,   // sprite-local UV [0..1]
               const QVector<int> &indices,
               QWidget *parent = nullptr)
        : QWidget(parent), m_sprite(sprite), m_hull(hullPoly), m_idx(indices)
    {
        setMinimumSize(160, 160);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (m_sprite.isNull()) return;

        QPainter p(this);
        p.setRenderHint(QPainter::SmoothPixmapTransform);

        // Fit sprite into widget with aspect-ratio letterboxing
        const int W = width(), H = height();
        const double sx = (double)W / m_sprite.width();
        const double sy = (double)H / m_sprite.height();
        const double scale = qMin(sx, sy);
        const int dw = (int)(m_sprite.width()  * scale);
        const int dh = (int)(m_sprite.height() * scale);
        const int ox = (W - dw) / 2;
        const int oy = (H - dh) / 2;
        const QRect dst(ox, oy, dw, dh);

        // Checker background
        QPixmap checker(16, 16);
        checker.fill(Qt::white);
        QPainter cp(&checker);
        cp.fillRect(0, 0, 8, 8, QColor(200, 200, 200));
        cp.fillRect(8, 8, 8, 8, QColor(200, 200, 200));
        p.fillRect(dst, QBrush(checker));
        p.drawImage(dst, m_sprite);

        if (m_hull.size() < 3) return;

        // Map sprite-local UV → widget pixel
        auto uvToPx = [&](const QPointF &uv) -> QPointF {
            return QPointF(ox + uv.x() * dw, oy + uv.y() * dh);
        };

        // Build widget-space polygon
        QPolygonF wpoly;
        for (const QPointF &uv : m_hull)
            wpoly << uvToPx(uv);

        const int N = m_hull.size();
        const int triCount = m_idx.size() / 3;

        // Fill triangles
        if (triCount > 0) {
            p.setBrush(QColor(0, 200, 80, 45));
            p.setPen(Qt::NoPen);
            for (int t = 0; t < triCount; ++t) {
                int i0 = m_idx[t*3+0], i1 = m_idx[t*3+1], i2 = m_idx[t*3+2];
                if (i0 >= N || i1 >= N || i2 >= N) continue;
                p.drawPolygon(QPolygonF() << wpoly[i0] << wpoly[i1] << wpoly[i2]);
            }
        }

        // Triangle edges (dotted)
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(0, 180, 80, 160), 1, Qt::DotLine));
        for (int t = 0; t < triCount; ++t) {
            int i0 = m_idx[t*3+0], i1 = m_idx[t*3+1], i2 = m_idx[t*3+2];
            if (i0 >= N || i1 >= N || i2 >= N) continue;
            p.drawLine(wpoly[i0], wpoly[i1]);
            p.drawLine(wpoly[i1], wpoly[i2]);
            p.drawLine(wpoly[i2], wpoly[i0]);
        }

        // Hull outline
        p.setPen(QPen(QColor(0, 220, 100), 2));
        p.drawPolygon(wpoly);

        // Vertex dots + index labels
        p.setBrush(QColor(0, 220, 100));
        p.setPen(Qt::NoPen);
        for (const QPointF &pt : wpoly)
            p.drawEllipse(pt, 4, 4);

        p.setPen(QColor(255, 255, 255));
        QFont f = p.font();
        f.setPointSize(7);
        f.setBold(true);
        p.setFont(f);
        for (int i = 0; i < wpoly.size(); ++i)
            p.drawText(wpoly[i] + QPointF(5, -3), QString::number(i));
    }

private:
    QImage      m_sprite;
    QPolygonF   m_hull;
    QVector<int> m_idx;
};

// ---------------------------------------------------------------------------
// HullPreviewDialog
// ---------------------------------------------------------------------------
HullPreviewDialog::HullPreviewDialog(const CatEntry &entry,
                                     const QImage   &atlasImage,
                                     QWidget        *parent)
    : QDialog(parent)
{
    const int spriteW = (int)(entry.right - entry.left);
    const int spriteH = (int)(entry.bottom - entry.top);

    setWindowTitle(QString("Hull — %1  (%2 vertices)")
                   .arg(QString::fromLocal8Bit(entry.texname))
                   .arg(entry.hull_verts.size()));
    setWindowFlags(windowFlags() | Qt::WindowMaximizeButtonHint);
    resize(540, 380);

    // --- Crop sprite from atlas -----------------------------------------
    QImage sprite;
    if (!atlasImage.isNull() && spriteW > 0 && spriteH > 0) {
        sprite = atlasImage.copy((int)entry.left, (int)entry.top, spriteW, spriteH);
        if (entry.rotated) {
            QTransform t;
            t.rotate(-90);
            sprite = sprite.transformed(t);
        }
    }

    // --- Convert atlas-space hull UVs to sprite-local UVs ---------------
    // Atlas UV: au = left/atlas_w + sprite_u * sprite_w/atlas_w
    // So sprite_u = (au * aw - left) / sprite_w
    // We don't have atlas size here, but the hull_verts are stored as
    // atlas UV [0..1] — reuse the same conversion used in onSpriteSelected.
    // Since atlas size is embedded in the UV values, we pass hull_verts
    // as-is; the canvas draws them in atlas UV space over the cropped
    // sprite which occupies [left_r..right_r] x [top_r..bottom_r].
    // Remap: sprite_u = (au - left_r) / (right_r - left_r)
    const float lu = entry.left_r, ru = entry.right_r;
    const float tv = entry.top_r,  bv = entry.bottom_r;
    const float du = ru - lu, dv = bv - tv;

    QPolygonF spritePoly;
    for (const QPointF &uv : entry.hull_verts) {
        double su = (du > 0) ? ((uv.x() - lu) / du) : uv.x();
        double sv = (dv > 0) ? ((uv.y() - tv) / dv) : uv.y();
        spritePoly << QPointF(su, sv);
    }

    // Fan triangulation indices
    const int N = spritePoly.size();
    QVector<int> indices;
    indices.reserve(3 * (N - 2));
    for (int i = 1; i < N - 1; ++i)
        indices << 0 << i << (i + 1);

    // --- Build UI -------------------------------------------------------
    auto *rootLayout  = new QVBoxLayout(this);
    auto *midLayout   = new QHBoxLayout;
    rootLayout->addLayout(midLayout);

    // Left: canvas
    auto *canvas = new HullCanvas(sprite, spritePoly, indices, this);
    canvas->setMinimumSize(220, 220);
    midLayout->addWidget(canvas, 3);

    // Right: UV table
    auto *table = new QTableWidget(N, 3, this);
    table->setHorizontalHeaderLabels(QStringList() << "Vtx" << "U (atlas)" << "V (atlas)");
    table->verticalHeader()->hide();
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setMinimumWidth(220);

    for (int i = 0; i < N; ++i) {
        const QPointF &uv = entry.hull_verts[i];
        table->setItem(i, 0, new QTableWidgetItem(QString::number(i)));
        table->setItem(i, 1, new QTableWidgetItem(QString::number(uv.x(), 'f', 5)));
        table->setItem(i, 2, new QTableWidgetItem(QString::number(uv.y(), 'f', 5)));
        // Highlight row when vertex is hovered — done via selection
    }

    // Sync table row selection with vertex highlight (optional visual)
    connect(table, &QTableWidget::currentCellChanged,
            this, [canvas](int row, int, int, int) {
        Q_UNUSED(row);
        canvas->update(); // future: highlight selected vertex
    });

    midLayout->addWidget(table, 2);

    // Bottom: info label + close
    QString info = QString("Sprite: %1 × %2 px  |  Hull: %3 vertices  |  %4 triangles")
                   .arg(spriteW).arg(spriteH).arg(N).arg(N - 2);
    auto *infoLabel = new QLabel(info, this);
    infoLabel->setStyleSheet("color: gray; font-size: 11px;");
    rootLayout->addWidget(infoLabel);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
    rootLayout->addWidget(buttons);
}
