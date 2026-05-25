/**
 * The source code is based on qpixeltool.h.
 * Original license follows.
 */

#pragma once

#include <qwidget.h>
#include <qpixmap.h>
#include <QPolygonF>
#include <QVector>

class PixelWidget : public QWidget
{
    Q_OBJECT
public:
    PixelWidget(QWidget *parent = 0);
    ~PixelWidget();
    
    void setSurface(const QImage &image);
    void setHighlightRect(const QRect &rect);

    // Set convex hull polygon for overlay drawing.
    // `poly` holds atlas-UV coordinates [0..1]; pass empty polygon to clear.
    // `triIndices` is the flat fan-triangulation index list (3*(N-2) entries).
    // `atlasSize` is the full atlas image size in pixels.
    void setHullOverlay(const QPolygonF &poly,
                        const QVector<int> &triIndices,
                        const QSize &atlasSize);

    QColor colorAtCurrentPosition() const;

signals:
    void zoomChanged(int);
    void mousePosition(int x, int y);
    void gridGeometry(const QRect &rect);
    void selectionCompleted(const QRect &imageRect);

public:
    void timerEvent(QTimerEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

    QSize sizeHint() const override;

public slots:
    void setZoom(int zoom);
    void setGridSize(int gridSize);
    void toggleGrid();
    void copyToClipboard();
    void saveToFile();
    void increaseGridSize() { setGridSize(m_gridSize + 1); }
    void decreaseGridSize() { setGridSize(m_gridSize - 1); }
    void increaseZoom() { setZoom(m_zoom + 1); }
    void decreaseZoom() { setZoom(m_zoom - 1); }

private:
    void startGridSizeVisibleTimer();
    double zoomValue() const { return m_zoom; }

    bool m_displayGridSize;
    bool m_mouseDown;

    int m_gridActive;
    int m_zoom;
    int m_gridSize;

    int m_displayGridSizeId;

    QPoint m_lastMousePos;
    QPoint m_dragStart;
    QPoint m_dragCurrent;
    QImage m_surface;
    QRect  m_highlightRect;

    QSize m_initialSize;
    QColor m_currentColor;

    // Hull overlay (set when a sprite with hull data is selected)
    QPolygonF  m_hullPoly;      // hull polygon in atlas UV [0..1]
    QVector<int> m_hullIndices; // fan triangulation indices
    QSize      m_atlasSize;     // atlas pixel dimensions for UV→pixel conversion
};
