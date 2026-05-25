#include "imageviewer.h"
#include "pixelwidget.h"
#include "iconsview.h"
#include "hullpreviewdialog.h"

#include <QDebug>
#include <QGuiApplication>
#include <QScreen>
#include <QPainter>
#include <QPixmap>
#include <QScrollBar>
#include <QTableWidget>
#include <QHeaderView>
#include <QFileInfo>
#include <QDir>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QVBoxLayout>
#include <QPushButton>
#include <QFileDialog>
#include <QSettings>
#include <QTimer>
#include <QWheelEvent>
#include <QMessageBox>

#include <cstdio>
#include <cstring>

static QString imageFormatStr(const QImage &img)
{
    QString fmt;
    switch (img.format()) {
    case QImage::Format_ARGB32:
    case QImage::Format_ARGB32_Premultiplied:
    case QImage::Format_RGBA8888:
    case QImage::Format_RGBA8888_Premultiplied:
        fmt = "RGBA"; break;
    case QImage::Format_RGB32:
    case QImage::Format_RGB888:
        fmt = "RGB"; break;
    case QImage::Format_Grayscale8:
    case QImage::Format_Grayscale16:
        fmt = "Grayscale"; break;
    default:
        fmt = QString("fmt%1").arg((int)img.format()); break;
    }
    return QString("%1 %2bpp").arg(fmt).arg(img.depth());
}

static inline unsigned char clamp(int x)
{
    if (x <= 0) return 0;
    if (x > 255) return 255;
    return (unsigned char)x;
}

QImage qimageFromRawImage(const QImage &image, float lowerValue, float upperValue, bool opaque, bool alpha)
{
    int width = image.width();
    int height = image.height();
    QImage img(width, height, QImage::Format_ARGB32);

    int offset = (int)(- lowerValue * 255);
    int scale  = (int)(256 / (upperValue - lowerValue));
    int aMask  = (opaque || alpha) ? 0xff : 0;

    for (int y = 0; y < height; ++y) {
        QRgb *dst = (QRgb *)img.scanLine(y);
        const int channels = image.depth() / 8;
        const unsigned char *src = image.constScanLine(y);
        for (int x = 0; x < width; ++x) {
            unsigned char rgba[4] = {0, 0, 0, 0xff};
            for (int c = 0; c < channels; ++c)
                rgba[c] = clamp(((*src++ + offset) * scale) >> 8);
            if (channels == 1) { rgba[1] = rgba[0]; rgba[2] = rgba[0]; }
            if (alpha) { rgba[2] = rgba[1] = rgba[0] = rgba[3]; }
            rgba[3] |= aMask;
            dst[x] = qRgba(rgba[0], rgba[1], rgba[2], rgba[3]);
        }
    }
    return img;
}


ImageViewer::ImageViewer(QWidget *parent, bool opaque, bool alpha)
    : QDialog(parent),
      m_image(),
      m_pixelWidget(nullptr),
      m_spriteWidget(nullptr),
      m_iconsView(nullptr)
{
    setupUi(this);
    opaqueCheckBox->setChecked(opaque);
    alphaCheckBox->setChecked(alpha);

    connect(lowerSpinBox, SIGNAL(valueChanged(double)), SLOT(slotUpdate()));
    connect(upperSpinBox, SIGNAL(valueChanged(double)), SLOT(slotUpdate()));
    connect(flipCheckBox,  SIGNAL(stateChanged(int)),   SLOT(slotUpdate()));
    connect(opaqueCheckBox,SIGNAL(stateChanged(int)),   SLOT(slotUpdate()));
    connect(alphaCheckBox, SIGNAL(stateChanged(int)),   SLOT(slotUpdate()));

    m_pixelWidget = new PixelWidget(scrollAreaWidgetContents);
    verticalLayout_2->addWidget(m_pixelWidget);

    m_spriteWidget = new PixelWidget(spriteScrollContents);
    m_spriteWidget->setZoom(4);
    spriteLayout->addWidget(m_spriteWidget);
    spritePanel->hide();

    m_iconsView = new IconsView(iconsScrollContents);
    iconsLayout->addWidget(m_iconsView);

    // Fix icon strip to its natural height so the splitter doesn't resize it
    iconsScrollArea->setFixedHeight(m_iconsView->sizeHint().height() + 4);

    // Move filePathLabel from the top of verticalLayout to just above catTable
    verticalLayout->removeWidget(filePathLabel);
    {
        QWidget *catSection = new QWidget;
        QVBoxLayout *cl = new QVBoxLayout(catSection);
        cl->setContentsMargins(0, 0, 0, 0);
        cl->setSpacing(2);
        cl->addWidget(filePathLabel);
        cl->addWidget(catTable);
        // catTable was at index 2 in mainSplitter — reparenting removes it automatically
        mainSplitter->addWidget(catSection);
    }

    // Give the atlas view ~75% of the horizontal space in viewSplitter
    viewSplitter->setSizes({750, 250});

    rectLabel->hide();
    pixelLabel->hide();

    // Cat table columns
    catTable->setColumnCount(9);
    catTable->setHorizontalHeaderLabels(
        QStringList() << "Idx" << "Name" << "Tex" << "Left" << "Top"
                      << "Right" << "Bottom" << "WxH" << "Hull");
    catTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    catTable->horizontalHeader()->setStretchLastSection(true);
    catTable->verticalHeader()->hide();

    scrollArea->viewport()->installEventFilter(this);

    connect(m_pixelWidget, SIGNAL(mousePosition(int,int)), this, SLOT(showPixel(int,int)));
    connect(m_pixelWidget, SIGNAL(gridGeometry(const QRect &)), this, SLOT(showGrid(const QRect &)));
    connect(m_pixelWidget, &PixelWidget::selectionCompleted, this, &ImageViewer::zoomToSelection);

    connect(catTable, SIGNAL(currentCellChanged(int,int,int,int)),
            this,     SLOT(onSpriteSelected(int,int,int,int)));

    connect(m_iconsView, &IconsView::spriteClicked, this, [this](int idx) {
        catTable->setCurrentCell(idx, 0);
    });

    connect(reloadButton, &QPushButton::clicked, this, &ImageViewer::reloadCurrent);
    connect(closeButton,  &QPushButton::clicked, this, &QWidget::close);

    buildMenuBar();

    setWindowTitle(QString("Texture Atlas Viewer  (v%1, build %2)")
                   .arg(APP_VERSION).arg(APP_BUILD));
}

ImageViewer::~ImageViewer() {}

void ImageViewer::setImage(const QImage &image)
{
    m_image = image;
    if (!m_image.isNull()) {
        qint64 bytes = (qint64)m_image.width() * m_image.height() * (m_image.depth() / 8);
        QString sizeStr = bytes >= 1024*1024
            ? QString("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1)
            : QString("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
        atlasInfoLabel->setText(QString("%1 × %2  |  %3  |  %4")
            .arg(m_image.width()).arg(m_image.height())
            .arg(imageFormatStr(m_image))
            .arg(sizeStr));
    } else {
        atlasInfoLabel->clear();
    }
    slotUpdate();
}

void ImageViewer::loadAtlas(const QString &imagePath)
{
    QImage img;
    if (!img.load(imagePath)) {
        qWarning() << "Cannot load image" << imagePath;
        return;
    }
    setImage(img);

    // Look for a .cat file with the same base name
    QFileInfo fi(imagePath);
    QString catPath = fi.dir().filePath(fi.completeBaseName() + ".cat");
    if (QFileInfo::exists(catPath))
        loadCat(catPath);
}

void ImageViewer::loadCat(const QString &catPath)
{
    m_currentCatPath = catPath;
    setWindowTitle(QString("Texture Atlas Viewer  (v%1, build %2)  —  %3")
                   .arg(APP_VERSION).arg(APP_BUILD)
                   .arg(QFileInfo(catPath).fileName()));
    m_catEntries.clear();
    m_pixelWidget->setHullOverlay(QPolygonF(), QVector<int>(), QSize());

    FILE *f = fopen(catPath.toLocal8Bit().constData(), "r");
    if (!f) {
        qWarning() << "Cannot open cat" << catPath;
        return;
    }

    CatEntry e;
    char tag = 0;
    while (fscanf(f, "%c;", &tag) == 1) {
        if (tag == 'I') {
            memset(&e, 0, sizeof(e));
            int n = fscanf(f,
                "%u;%255[^;];%255[^;];%255[^;];%d;%u;%u;"
                "%u;%u;%u;%u;%u;%u;"
                "%f;%f;"
                "%d;%d;%d;%d;"
                "%f;%f;%f;%f;"
                "%f;%f;%f;%f",
                &e.index, e.holder, e.texname, e.texpath,
                &e.rotated, &e.format, &e.bpp,
                &e.left, &e.top, &e.right, &e.bottom,
                &e.w, &e.h,
                &e.width_r, &e.height_r,
                &e.cl, &e.cr, &e.ct, &e.cb,
                &e.cl_r, &e.cr_r, &e.ct_r, &e.cb_r,
                &e.left_r, &e.top_r, &e.right_r, &e.bottom_r);
            // Consume rest of I line, then check for following H line.
            { int c; while ((c = fgetc(f)) != '\n' && c != EOF) {} }
            if (n != 27) continue;
            e.has_hull = false;
            e.hull_verts.clear();
            // Peek: if next line starts with 'H', parse hull.
            int peek = fgetc(f);
            if (peek == 'H') {
                int hull_n = 0;
                if (fscanf(f, ";%d", &hull_n) == 1 && hull_n >= 3 && hull_n <= 8) {
                    e.hull_verts.reserve(hull_n);
                    bool ok = true;
                    for (int vi = 0; vi < hull_n && ok; ++vi) {
                        float u = 0.f, v = 0.f;
                        ok = (fscanf(f, ";%f;%f", &u, &v) == 2);
                        if (ok) e.hull_verts.append(QPointF((double)u, (double)v));
                    }
                    e.has_hull = ok && (e.hull_verts.size() == hull_n);
                }
                { int c; while ((c = fgetc(f)) != '\n' && c != EOF) {} }
            } else if (peek != EOF) {
                ungetc(peek, f);
            }
            m_catEntries.append(e);
        } else {
            // Unknown tag — skip line.
            int c; while ((c = fgetc(f)) != '\n' && c != EOF) {}
        }
    }
    fclose(f);

    populateCatTable();

    QFileInfo catFi(catPath);
    qint64 catBytes = catFi.size();
    QString catSizeStr = catBytes >= 1024
        ? QString("%1 KB").arg(catBytes / 1024.0, 0, 'f', 1)
        : QString("%1 B").arg(catBytes);
    filePathLabel->setText(QString("%1  |  %2 entries  |  %3")
        .arg(catPath)
        .arg(m_catEntries.size())
        .arg(catSizeStr));

    // If we don't have an image yet, try to find the atlas alongside the .cat
    if (m_image.isNull()) {
        QFileInfo fi(catPath);
        static const char *exts[] = { ".png", ".jpg", ".jpeg", ".bmp", ".tga", nullptr };
        for (int i = 0; exts[i]; ++i) {
            QString imgPath = fi.dir().filePath(fi.completeBaseName() + exts[i]);
            if (QFileInfo::exists(imgPath)) {
                QImage img;
                if (img.load(imgPath)) {
                    setImage(img);
                    break;
                }
            }
        }
    }
}

void ImageViewer::populateCatTable()
{
    catTable->setRowCount(m_catEntries.size());
    for (int i = 0; i < m_catEntries.size(); ++i) {
        const CatEntry &e = m_catEntries[i];
        catTable->setItem(i, 0, new QTableWidgetItem(QString::number(e.index)));
        catTable->setItem(i, 1, new QTableWidgetItem(QString::fromLocal8Bit(e.holder)));
        catTable->setItem(i, 2, new QTableWidgetItem(QString::fromLocal8Bit(e.texname)));
        catTable->setItem(i, 3, new QTableWidgetItem(QString::number(e.left)));
        catTable->setItem(i, 4, new QTableWidgetItem(QString::number(e.top)));
        catTable->setItem(i, 5, new QTableWidgetItem(QString::number(e.right)));
        catTable->setItem(i, 6, new QTableWidgetItem(QString::number(e.bottom)));
        catTable->setItem(i, 7, new QTableWidgetItem(
            QString("%1x%2").arg(e.right - e.left).arg(e.bottom - e.top)));
        // Hull column: small button for sprites with hull data, dash otherwise
        if (e.has_hull) {
            auto *btn = new QPushButton(
                QString("⬡ %1 pts").arg(e.hull_verts.size()), catTable);
            btn->setFlat(true);
            btn->setStyleSheet("font-size:10px; padding:1px 4px;");
            btn->setToolTip("Click to view hull polygon and UV coordinates");
            connect(btn, &QPushButton::clicked, this, [this, i]() {
                const CatEntry &entry = m_catEntries[i];
                auto *dlg = new HullPreviewDialog(entry, m_image, this);
                dlg->setAttribute(Qt::WA_DeleteOnClose);
                dlg->show();
            });
            catTable->setCellWidget(i, 8, btn);
        } else {
            catTable->setItem(i, 8, new QTableWidgetItem("—"));
        }
    }
    populateIconsView();
}

void ImageViewer::populateIconsView()
{
    QList<QImage> sprites;
    QStringList   names;
    for (const CatEntry &e : m_catEntries) {
        QRect r((int)e.left, (int)e.top,
                (int)(e.right - e.left), (int)(e.bottom - e.top));
        QImage crop;
        if (!m_image.isNull() && r.isValid())
            crop = m_image.copy(r);
        if (!crop.isNull() && e.rotated) {
            QTransform t;
            t.rotate(-90);
            crop = crop.transformed(t);
        }
        sprites.append(crop);
        names.append(QString::fromLocal8Bit(e.texname));
    }
    m_iconsView->setSprites(sprites, names);
}

void ImageViewer::onSpriteSelected(int row, int /*col*/, int /*prevRow*/, int /*prevCol*/)
{
    if (row < 0 || row >= m_catEntries.size()) {
        m_pixelWidget->setHighlightRect(QRect());
        m_pixelWidget->setHullOverlay(QPolygonF(), QVector<int>(), QSize());
        m_iconsView->setSelected(-1);
        spritePanel->hide();
        return;
    }
    spritePanel->show();

    m_iconsView->setSelected(row);

    const CatEntry &e = m_catEntries[row];
    QRect atlasRect((int)e.left, (int)e.top,
                    (int)(e.right - e.left), (int)(e.bottom - e.top));

    // Highlight in atlas view
    m_pixelWidget->setHighlightRect(atlasRect);

    // Push hull overlay (or clear it if no hull)
    if (e.has_hull && !e.hull_verts.isEmpty()) {
        // Build fan triangulation indices from vertex count
        const int N = e.hull_verts.size();
        QVector<int> indices;
        indices.reserve(3 * (N - 2));
        for (int i = 1; i < N - 1; ++i) {
            indices << 0 << i << i + 1;
        }
        m_pixelWidget->setHullOverlay(QPolygonF(e.hull_verts),
                                      indices,
                                      m_image.size());
    } else {
        m_pixelWidget->setHullOverlay(QPolygonF(), QVector<int>(), QSize());
    }

    // Scroll atlas view to show the sprite
    scrollArea->ensureVisible(atlasRect.center().x(), atlasRect.center().y(), 100, 100);

    // Crop sprite and show in sprite widget
    spriteNameLabel->setText(QString::fromLocal8Bit(e.texname));
    if (!m_image.isNull() && atlasRect.isValid()) {
        QImage crop = m_image.copy(atlasRect);
        if (e.rotated)
        {
            // Rotate 90° counter-clockwise to restore original orientation
            QTransform t;
            t.rotate(-90);
            crop = crop.transformed(t);
        }
        m_spriteWidget->setSurface(crop);
    }
}

void ImageViewer::zoomToSelection(const QRect &imageRect)
{
    if (imageRect.isEmpty()) return;
    int vw = scrollArea->viewport()->width();
    int vh = scrollArea->viewport()->height();
    int zw = imageRect.width()  > 0 ? vw / imageRect.width()  : 1;
    int zh = imageRect.height() > 0 ? vh / imageRect.height() : 1;
    int z  = qMax(1, qMin(15, qMin(zw, zh)));
    m_pixelWidget->setZoom(z);
    // Defer scroll until after the layout update triggered by setZoom completes.
    int cx = imageRect.center().x() * z - vw / 2;
    int cy = imageRect.center().y() * z - vh / 2;
    QTimer::singleShot(0, this, [this, cx, cy]() {
        scrollArea->horizontalScrollBar()->setValue(cx);
        scrollArea->verticalScrollBar()->setValue(cy);
    });
}

bool ImageViewer::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == scrollArea->viewport() && event->type() == QEvent::Wheel) {
        QWheelEvent *we = static_cast<QWheelEvent *>(event);
        if (we->modifiers() & Qt::ControlModifier) {
            if (we->angleDelta().y() > 0)
                m_pixelWidget->increaseZoom();
            else
                m_pixelWidget->decreaseZoom();
            return true; // eat — don't scroll the area
        }
    }
    return QDialog::eventFilter(obj, event);
}

void ImageViewer::buildMenuBar()
{
    QSettings settings;
    m_recentFiles = settings.value("recentFiles").toStringList();

    QMenuBar *mb = new QMenuBar(this);
    verticalLayout->insertWidget(0, mb);
    mb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    QMenu *fileMenu = mb->addMenu(tr("&File"));

    QAction *openAct = fileMenu->addAction(tr("&Open..."), this, &ImageViewer::openFile);
    openAct->setShortcut(QKeySequence::Open);

    m_recentMenu = fileMenu->addMenu(tr("Open &Recent"));
    updateRecentMenu();

    fileMenu->addSeparator();
    fileMenu->addAction(tr("&Close"), this, &QWidget::close, QKeySequence::Close);

    QMenu *helpMenu = mb->addMenu(tr("&Help"));
    helpMenu->addAction(tr("&About texpack-viewer..."), this, [this]() {
        QMessageBox mb(this);
        mb.setWindowTitle(tr("About texpack-viewer"));
        mb.setIconPixmap(QPixmap(":/mondrine.png").scaled(128, 128, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        mb.setText(tr("<b>texpack-viewer</b> v%1 (build %2)").arg(APP_VERSION).arg(APP_BUILD));
        mb.setInformativeText(tr(
            "Texture atlas viewer for .cat files produced by <b>texpack</b>.<br><br>"
            "Supports RGBA/RGB/paletted images, sprite browsing,<br>"
            "BMFont atlas preview, and zoom via Ctrl+Wheel."));
        mb.exec();
    });
}

void ImageViewer::updateRecentMenu()
{
    m_recentMenu->clear();
    for (int i = 0; i < m_recentFiles.size(); ++i) {
        const QString &path = m_recentFiles[i];
        QAction *a = m_recentMenu->addAction(
            QString("&%1 %2").arg(i + 1).arg(QFileInfo(path).fileName()));
        a->setData(path);
        a->setStatusTip(path);
        connect(a, &QAction::triggered, this, &ImageViewer::openRecentFile);
    }
    m_recentMenu->setEnabled(!m_recentFiles.isEmpty());
}

void ImageViewer::addToRecent(const QString &path)
{
    m_recentFiles.removeAll(path);
    m_recentFiles.prepend(path);
    while (m_recentFiles.size() > kMaxRecent)
        m_recentFiles.removeLast();
    QSettings().setValue("recentFiles", m_recentFiles);
    updateRecentMenu();
}

void ImageViewer::openFile()
{
    QSettings settings;
    QString dir = settings.value("lastPath", QDir::homePath()).toString();
    QString path = QFileDialog::getOpenFileName(
        this, tr("Open catalog or image"), dir,
        tr("Catalog files (*.cat);;Image files (*.png *.jpg *.jpeg *.bmp *.tga);;All files (*.*)"));
    if (path.isEmpty())
        return;
    settings.setValue("lastPath", QFileInfo(path).absolutePath());
    addToRecent(path);
    if (path.endsWith(".cat", Qt::CaseInsensitive))
        loadCat(path);
    else
        loadAtlas(path);
}

void ImageViewer::reloadCurrent()
{
    if (m_currentCatPath.isEmpty())
        return;
    m_image = QImage();
    loadCat(m_currentCatPath);
}

void ImageViewer::openRecentFile()
{
    QAction *a = qobject_cast<QAction *>(sender());
    if (!a) return;
    const QString path = a->data().toString();
    if (!QFileInfo::exists(path)) {
        m_recentFiles.removeAll(path);
        QSettings().setValue("recentFiles", m_recentFiles);
        updateRecentMenu();
        return;
    }
    if (path.endsWith(".cat", Qt::CaseInsensitive))
        loadCat(path);
    else
        loadAtlas(path);
    addToRecent(path);
}

void ImageViewer::slotUpdate()
{
    double lowerValue = lowerSpinBox->value();
    double upperValue = upperSpinBox->value();
    bool opaque = opaqueCheckBox->isChecked();
    bool alpha  = alphaCheckBox->isChecked();

    m_convertedImage = qimageFromRawImage(m_image, lowerValue, upperValue, opaque, alpha);

    if (flipCheckBox->isChecked())
        m_convertedImage = m_convertedImage.mirrored(false, true);

    m_pixelWidget->setSurface(m_convertedImage);
    if (!m_catEntries.isEmpty())
        populateIconsView();
    updateGeometry();
}

QSize ImageViewer::sizeHint() const
{
    int vScrollWidth  = scrollArea->verticalScrollBar() ?
                        scrollArea->verticalScrollBar()->width() : 0;
    int hScrollHeight = scrollArea->horizontalScrollBar() ?
                        scrollArea->horizontalScrollBar()->height() : 0;
    QSize optimalWindowSize(m_convertedImage.width() + vScrollWidth + 360,
                            m_convertedImage.height() + hScrollHeight + 200);

    QRect screenRect = QGuiApplication::primaryScreen()->availableGeometry();
    const float maxPct = 0.85f;
    QSize maxSize((int)(maxPct * screenRect.width()), (int)(maxPct * screenRect.height()));

    return QSize(qMin(optimalWindowSize.width(), maxSize.width()),
                 qMin(optimalWindowSize.height(), maxSize.height()));
}

void ImageViewer::resizeEvent(QResizeEvent *e)
{
    QWidget::resizeEvent(e);
}

template <class T>
static QString createPixelLabel(QImage &img, int x, int y)
{
    if (x < 0 || y < 0 || x >= img.width() || y >= img.height())
        return QString::fromLatin1("(Out of bounds)");

    const int channels = img.depth() / 8;
    unsigned char *loc = img.scanLine(y) + x * channels;
    T *pixel = (T *)loc;

    QString label = QLatin1String("[");
    label += QString::fromLatin1("%1").arg((double)pixel[0], 0, 'g', 9);
    for (int c = 1; c < channels; ++c)
        label += QString::fromLatin1(", %1").arg((double)pixel[c], 0, 'g', 9);
    label += QLatin1String("]");
    return label;
}

void ImageViewer::showPixel(int x, int y)
{
    xSpinBox->setValue(x);
    ySpinBox->setValue(y);

    if (m_image.isNull()) return;

    if (flipCheckBox->isChecked())
        y = m_convertedImage.height() - y - 1;

    QString label = tr("Pixel: ");
    label += createPixelLabel<unsigned char>(m_image, x, y);
    pixelLabel->setText(label);
    pixelLabel->show();
}

void ImageViewer::showGrid(const QRect &rect)
{
    if (rect.isEmpty()) { rectLabel->hide(); return; }
    rectLabel->setText(tr("Grid: [%1, %2, %3, %4]")
        .arg(rect.x()).arg(rect.y()).arg(rect.width()).arg(rect.height()));
    rectLabel->show();
}
