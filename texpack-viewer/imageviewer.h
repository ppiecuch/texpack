#pragma once

#include "ui_imageviewer.h"
#include <QDialog>
#include <QVector>
#include <QStringList>
#include <QPolygonF>

class PixelWidget;
class IconsView;
class QLabel;
class QMenu;
class QAction;

struct CatEntry {
    unsigned index;
    char holder[256], texname[256], texpath[256];
    int  rotated;
    unsigned format, bpp;
    unsigned left, top, right, bottom;
    unsigned w, h;
    float width_r, height_r;
    int  cl, cr, ct, cb;
    float cl_r, cr_r, ct_r, cb_r;
    float left_r, top_r, right_r, bottom_r;

    // Optional hull mesh (fields 27+). Stored as atlas-UV pairs [0..1].
    // hull_verts is the polygon; fan triangulation is implicit (pivot = verts[0]).
    QVector<QPointF> hull_verts;  // atlas UV coords
    bool has_hull = false;
};

class ImageViewer : public QDialog, public Ui_ImageViewer
{
    Q_OBJECT
public:
    ImageViewer(QWidget *parent = 0, bool opaque = false, bool alpha = false);
    ~ImageViewer();

    void setImage(const QImage &image);

    void loadAtlas(const QString &imagePath);
    void loadCat(const QString &catPath);

    QSize sizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void slotUpdate();
    void showPixel(int, int);
    void showGrid(const QRect &rect);
    void onSpriteSelected(int row, int col, int prevRow, int prevCol);
    void openFile();
    void openRecentFile();
    void reloadCurrent();
    void zoomToSelection(const QRect &imageRect);

private:
    void populateCatTable();
    void populateIconsView();
    void buildMenuBar();
    void updateRecentMenu();
    void addToRecent(const QString &path);

    QImage m_image;
    QImage m_convertedImage;
    PixelWidget *m_pixelWidget;
    PixelWidget *m_spriteWidget;
    IconsView   *m_iconsView;

    QVector<CatEntry> m_catEntries;

    QString      m_currentCatPath;

    QMenu       *m_recentMenu  = nullptr;
    QStringList  m_recentFiles;
    static constexpr int kMaxRecent = 10;
};
