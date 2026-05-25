/**
 * The source code is based on qpixeltool.cpp.
 * Original license follows.
 */

#include "pixelwidget.h"

#include <qapplication.h>
#ifndef QT_NO_CLIPBOARD
#include <qclipboard.h>
#endif
#include <qpainter.h>
#include <qevent.h>
#include <qfiledialog.h>
#include <qmenu.h>
#include <qactiongroup.h>

#include <qdebug.h>

PixelWidget::PixelWidget(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QLatin1String("PixelTool"));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    m_gridSize = 1;
    m_gridActive = 0;
    m_zoom = 1;
    m_displayGridSize = false;
    m_displayGridSizeId = 0;

    m_mouseDown = false;

    m_initialSize = QSize(250, 250);

    setMouseTracking(true);
    setAutoFillBackground(true);
}

PixelWidget::~PixelWidget()
{
}

void PixelWidget::setSurface(const QImage &image)
{
    m_surface = image;
    updateGeometry();
    update();
}

void PixelWidget::setHighlightRect(const QRect &rect)
{
    m_highlightRect = rect;
    update();
}

void PixelWidget::setHullOverlay(const QPolygonF &poly,
                                 const QVector<int> &triIndices,
                                 const QSize &atlasSize)
{
    m_hullPoly    = poly;
    m_hullIndices = triIndices;
    m_atlasSize   = atlasSize;
    update();
}

void PixelWidget::timerEvent(QTimerEvent *event)
{
    if (event->timerId() == m_displayGridSizeId) {
        killTimer(m_displayGridSizeId);
        m_displayGridSize = false;
    }
}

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

void render_string(QPainter *p, int w, int h, const QString &text, int flags)
{
    p->setBrush(QColor(255, 255, 255, 191));
    p->setPen(Qt::black);
    QRect bounds;
    p->drawText(0, 0, w, h, Qt::TextDontPrint | flags, text, &bounds);

    if (bounds.x() == 0) bounds.adjust(0, 0, 10, 0);
    else bounds.adjust(-10, 0, 0, 0);

    if (bounds.y() == 0) bounds.adjust(0, 0, 0, 10);
    else bounds.adjust(0, -10, 0, 0);

    p->drawRect(bounds);
    p->drawText(bounds, flags, text);
}

void PixelWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);

    int w = width();
    int h = height();

    if (!m_surface.isNull()) {
        int imgW = (int)(m_surface.width()  * zoomValue());
        int imgH = (int)(m_surface.height() * zoomValue());
        p.fillRect(0, 0, imgW, imgH, checkerBrush());
    }

    p.save();
    p.scale(zoomValue(), zoomValue());
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    p.drawImage(0, 0, m_surface);
    p.scale(1/zoomValue(), 1/zoomValue());
    p.restore();

    // Draw the grid on top.
    if (m_gridActive) {
        p.setPen(m_gridActive == 1 ? QColor(128, 128, 128) : Qt::white);
        int incr = m_gridSize * zoomValue();
        for (int x=0; x<w; x+=incr)
            p.drawLine(x, 0, x, h);
        for (int y=0; y<h; y+=incr)
            p.drawLine(0, y, w, y);
    }

    // Draw highlight rect for selected sprite.
    if (!m_highlightRect.isNull()) {
        int z = (int)zoomValue();
        QRect hr(m_highlightRect.x() * z, m_highlightRect.y() * z,
                 m_highlightRect.width() * z, m_highlightRect.height() * z);
        p.setBrush(QColor(255, 160, 0, 55));
        p.setPen(QPen(QColor(255, 128, 0), 2));
        p.drawRect(hr.adjusted(0, 0, -1, -1));
    }

    // Draw convex hull polygon + fan triangulation overlay for selected sprite.
    if (!m_hullPoly.isEmpty() && m_atlasSize.isValid()
            && m_atlasSize.width() > 0 && m_atlasSize.height() > 0) {
        const double z  = zoomValue();
        const double aw = m_atlasSize.width();
        const double ah = m_atlasSize.height();

        // Map atlas-UV [0..1] → widget pixels
        auto uvToWidget = [&](const QPointF &uv) -> QPointF {
            return QPointF(uv.x() * aw * z, uv.y() * ah * z);
        };

        // Build pixel-space polygon
        QPolygonF widgetPoly;
        widgetPoly.reserve(m_hullPoly.size());
        for (const QPointF &uv : m_hullPoly)
            widgetPoly << uvToWidget(uv);

        // Fill triangles with semi-transparent green tint
        const int N = m_hullPoly.size();
        const int triCount = m_hullIndices.size() / 3;
        if (triCount > 0 && N >= 3) {
            p.setBrush(QColor(0, 200, 80, 35));
            p.setPen(Qt::NoPen);
            for (int t = 0; t < triCount; ++t) {
                int i0 = m_hullIndices[t * 3 + 0];
                int i1 = m_hullIndices[t * 3 + 1];
                int i2 = m_hullIndices[t * 3 + 2];
                if (i0 >= N || i1 >= N || i2 >= N) continue;
                QPolygonF tri;
                tri << widgetPoly[i0] << widgetPoly[i1] << widgetPoly[i2];
                p.drawPolygon(tri);
            }
        }

        // Draw triangle edge lines (thin, semi-transparent)
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(0, 180, 80, 160), 1, Qt::DotLine));
        for (int t = 0; t < triCount; ++t) {
            int i0 = m_hullIndices[t * 3 + 0];
            int i1 = m_hullIndices[t * 3 + 1];
            int i2 = m_hullIndices[t * 3 + 2];
            if (i0 >= N || i1 >= N || i2 >= N) continue;
            p.drawLine(widgetPoly[i0], widgetPoly[i1]);
            p.drawLine(widgetPoly[i1], widgetPoly[i2]);
            p.drawLine(widgetPoly[i2], widgetPoly[i0]);
        }

        // Draw hull outline on top (bright, solid)
        p.setPen(QPen(QColor(0, 220, 100), 2, Qt::SolidLine));
        p.drawPolygon(widgetPoly);

        // Draw hull vertex dots
        p.setBrush(QColor(0, 220, 100));
        p.setPen(Qt::NoPen);
        const int dot = qMax(3, (int)(z * 3));
        for (const QPointF &pt : widgetPoly)
            p.drawEllipse(pt, dot / 2.0, dot / 2.0);
    }

    QFont f(QLatin1String("courier"));
    f.setBold(true);
    p.setFont(f);

    if (m_displayGridSize) {
        render_string(&p, w, h,
            QString::fromLatin1("Grid size: %1").arg(m_gridSize),
                      Qt::AlignBottom | Qt::AlignLeft);
    }

    if (m_mouseDown && m_dragStart != m_dragCurrent) {
        int x1 = (m_dragStart.x() / zoomValue()) * zoomValue();
        int y1 = (m_dragStart.y() / zoomValue()) * zoomValue();
        int x2 = (m_dragCurrent.x() / zoomValue()) * zoomValue();
        int y2 = (m_dragCurrent.y() / zoomValue()) * zoomValue();
        QRect r = QRect(x1, y1, x2 - x1, y2 - y1).normalized();
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(Qt::red, 3, Qt::SolidLine));
        p.drawRect(r);
        p.setPen(QPen(Qt::black, 1, Qt::SolidLine));
        p.drawRect(r);

        QRect rect(
            int(r.x() / zoomValue()),
            int(r.y() / zoomValue()),
            int(r.width() / zoomValue()),
            int(r.height() / zoomValue()));
        emit gridGeometry(rect);
    } else {
        QRect empty;
        emit gridGeometry(empty);
    }


}

void PixelWidget::keyPressEvent(QKeyEvent *e)
{
    switch (e->key()) {
    case Qt::Key_Plus:
        increaseZoom();
        break;
    case Qt::Key_Minus:
        decreaseZoom();
        break;
    case Qt::Key_PageUp:
        setGridSize(m_gridSize + 1);
        break;
    case Qt::Key_PageDown:
        setGridSize(m_gridSize - 1);
        break;
    case Qt::Key_G:
        toggleGrid();
        break;
    case Qt::Key_C:
        if (e->modifiers() & Qt::ControlModifier)
            copyToClipboard();
        break;
    case Qt::Key_S:
        if (e->modifiers() & Qt::ControlModifier) {
            releaseKeyboard();
            saveToFile();
        }
        break;
    case Qt::Key_Control:
        grabKeyboard();
        break;
    }
}

void PixelWidget::keyReleaseEvent(QKeyEvent *e)
{
    switch(e->key()) {
    case Qt::Key_Control:
        releaseKeyboard();
        break;
    default:
        break;
    }
}

void PixelWidget::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
}

void PixelWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (m_mouseDown)
        m_dragCurrent = e->pos();

    int x = (int)(e->position().x() / zoomValue());
    int y = (int)(e->position().y() / zoomValue());

    if (x < m_surface.width() && y < m_surface.height() && x >= 0 && y >= 0) {
        m_currentColor = m_surface.pixel(x, y);
    } else
        m_currentColor = QColor();

    emit mousePosition(x, y);
    update();
}

void PixelWidget::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton)
        m_mouseDown = true;
    m_dragStart = e->pos();
}

void PixelWidget::mouseReleaseEvent(QMouseEvent *)
{
    if (m_mouseDown && m_dragStart != m_dragCurrent) {
        QRect r = QRect(m_dragStart, m_dragCurrent).normalized();
        QRect imageRect(
            int(r.x()      / zoomValue()),
            int(r.y()      / zoomValue()),
            int(r.width()  / zoomValue()),
            int(r.height() / zoomValue()));
        if (!imageRect.isEmpty())
            emit selectionCompleted(imageRect);
    }
    m_mouseDown = false;
}

void PixelWidget::mouseDoubleClickEvent(QMouseEvent *)
{
    setZoom(1);
}

void PixelWidget::wheelEvent(QWheelEvent *e)
{
    if (e->modifiers() & Qt::ControlModifier) {
        if (e->angleDelta().y() > 0)
            increaseZoom();
        else
            decreaseZoom();
        e->accept();
    } else {
        QWidget::wheelEvent(e);
    }
}

void PixelWidget::contextMenuEvent(QContextMenuEvent *e)
{
    QMenu menu;

    QAction title(QLatin1String("Surface Pixel Tool"), &menu);
    title.setEnabled(false);

    // Grid color options...
    QActionGroup gridGroup(this);
    QAction whiteGrid(QLatin1String("White grid"), &gridGroup);
    whiteGrid.setCheckable(true);
    whiteGrid.setChecked(m_gridActive == 2);
    whiteGrid.setShortcut(QKeySequence(Qt::Key_G));
    QAction blackGrid(QLatin1String("Black grid"), &gridGroup);
    blackGrid.setCheckable(true);
    blackGrid.setChecked(m_gridActive == 1);
    blackGrid.setShortcut(QKeySequence(Qt::Key_G));
    QAction noGrid(QLatin1String("No grid"), &gridGroup);
    noGrid.setCheckable(true);
    noGrid.setChecked(m_gridActive == 0);
    noGrid.setShortcut(QKeySequence(Qt::Key_G));

    // Grid size options
    QAction incrGrid(QLatin1String("Increase grid size"), &menu);
    incrGrid.setShortcut(QKeySequence(Qt::Key_PageUp));
    connect(&incrGrid, SIGNAL(triggered()), this, SLOT(increaseGridSize()));
    QAction decrGrid(QLatin1String("Decrease grid size"), &menu);
    decrGrid.setShortcut(QKeySequence(Qt::Key_PageDown));
    connect(&decrGrid, SIGNAL(triggered()), this, SLOT(decreaseGridSize()));

    // Zoom options
    QAction incrZoom(QLatin1String("Zoom in"), &menu);
    incrZoom.setShortcut(QKeySequence(Qt::Key_Plus));
    connect(&incrZoom, SIGNAL(triggered()), this, SLOT(increaseZoom()));
    QAction decrZoom(QLatin1String("Zoom out"), &menu);
    decrZoom.setShortcut(QKeySequence(Qt::Key_Minus));
    connect(&decrZoom, SIGNAL(triggered()), this, SLOT(decreaseZoom()));

    // Copy to clipboard / save
    QAction save(QLatin1String("Save as image"), &menu);
    save.setShortcut(QKeySequence(QLatin1String("Ctrl+S")));
    connect(&save, SIGNAL(triggered()), this, SLOT(saveToFile()));
#ifndef QT_NO_CLIPBOARD
    QAction copy(QLatin1String("Copy to clipboard"), &menu);
    copy.setShortcut(QKeySequence(QLatin1String("Ctrl+C")));
    connect(&copy, SIGNAL(triggered()), this, SLOT(copyToClipboard()));
#endif

    menu.addAction(&title);
    menu.addSeparator();
    menu.addAction(&whiteGrid);
    menu.addAction(&blackGrid);
    menu.addAction(&noGrid);
    menu.addSeparator();
    menu.addAction(&incrGrid);
    menu.addAction(&decrGrid);
    menu.addSeparator();
    menu.addAction(&incrZoom);
    menu.addAction(&decrZoom);
    menu.addSeparator();
    menu.addAction(&save);
#ifndef QT_NO_CLIPBOARD
    menu.addAction(&copy);
#endif

    menu.exec(mapToGlobal(e->pos()));

    if (noGrid.isChecked()) m_gridActive = 0;
    else if (blackGrid.isChecked()) m_gridActive = 1;
    else m_gridActive = 2;
}

QSize PixelWidget::sizeHint() const
{
    if (m_surface.isNull())
        return m_initialSize;

    QSize sz(m_surface.width() * zoomValue(),
             m_surface.height() * zoomValue());
    return sz;
}

void PixelWidget::startGridSizeVisibleTimer()
{
    if (m_gridActive) {
        if (m_displayGridSizeId > 0)
            killTimer(m_displayGridSizeId);
        m_displayGridSizeId = startTimer(5000);
        m_displayGridSize = true;
        update();
    }
}

void PixelWidget::setZoom(int zoom)
{
    if (zoom > 0 && zoom != m_zoom) {
        QPoint pos = m_lastMousePos;
        m_lastMousePos = QPoint();
        m_zoom = zoom;
        m_lastMousePos = pos;
        m_dragStart = m_dragCurrent = QPoint();

        if (m_zoom == 1)
            m_gridActive = 0;
        else if (!m_gridActive)
            m_gridActive = 1;

        zoomChanged(m_zoom);
        updateGeometry();
        update();
    }
}

void PixelWidget::toggleGrid()
{
    if (++m_gridActive > 2)
        m_gridActive = 0;
    update();
}

void PixelWidget::setGridSize(int gridSize)
{
    if (m_gridActive && gridSize > 0) {
        m_gridSize = gridSize;
        startGridSizeVisibleTimer();
        update();
    }
}

void PixelWidget::copyToClipboard()
{
    QClipboard *cb = QApplication::clipboard();
    cb->setImage(m_surface);
}

void PixelWidget::saveToFile()
{
    QString name = QFileDialog::getSaveFileName(this, QLatin1String("Save as image"), QString(), QLatin1String("*.png"));
    if (!name.isEmpty()) {
        if (!name.endsWith(QLatin1String(".png")))
            name.append(QLatin1String(".png"));
        m_surface.save(name, "PNG");
    }
}

QColor PixelWidget::colorAtCurrentPosition() const
{
    return m_currentColor;
}
