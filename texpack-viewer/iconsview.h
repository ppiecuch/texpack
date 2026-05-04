#ifndef ICONSVIEW_H
#define ICONSVIEW_H

#include <QWidget>
#include <QList>
#include <QPixmap>
#include <QImage>
#include <QStringList>

class IconsView : public QWidget
{
    Q_OBJECT
public:
    explicit IconsView(QWidget *parent = nullptr);

    void setSprites(const QList<QImage> &sprites, const QStringList &names = {});
    void setSelected(int index);

    QSize sizeHint() const override;

signals:
    void spriteClicked(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private:
    int indexAt(int x) const;
    int itemWidth(int i) const;

    QList<QPixmap> m_thumbs;
    QStringList    m_names;
    QList<int>     m_xOffsets;
    int            m_selected = -1;

    static constexpr int kThumbH  = 72;
    static constexpr int kNameH   = 14;
    static constexpr int kPadding = 6;
};

#endif // ICONSVIEW_H
