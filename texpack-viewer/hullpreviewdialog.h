#pragma once

#include <QDialog>
#include <QImage>
#include <QPolygonF>
#include <QSize>
#include <QRect>

struct CatEntry;

// ---------------------------------------------------------------------------
// HullPreviewDialog
//
// Opens when the user clicks the "Hull" button on a cat table row.
// Shows:
//   - left:  sprite crop with hull polygon + fan triangulation overlaid
//   - right: table of hull vertex UV coordinates (atlas-space [0..1])
// ---------------------------------------------------------------------------
class HullPreviewDialog : public QDialog
{
    Q_OBJECT
public:
    explicit HullPreviewDialog(const CatEntry &entry,
                               const QImage   &atlasImage,
                               QWidget        *parent = nullptr);
};
