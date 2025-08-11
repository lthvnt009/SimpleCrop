#ifndef ICONFACTORY_H
#define ICONFACTORY_H

#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QColor>
#include <QPainterPath>

// Namespace chứa các hàm để tạo icon bằng QPainter
namespace IconFactory {

// Hàm helper để thiết lập các thuộc tính chung cho QPainter
inline void setupPainter(QPainter &painter, const QColor &color) {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
}

// Icon Lưu (Save) - Biểu tượng đĩa mềm
inline QIcon createSaveIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    QPainterPath path;
    path.moveTo(6, 6);
    path.lineTo(26, 6);
    path.lineTo(26, 26);
    path.lineTo(6, 26);
    path.closeSubpath();
    path.moveTo(22, 6);
    path.lineTo(22, 14);
    path.lineTo(10, 14);
    path.lineTo(10, 6);
    painter.drawPath(path);
    painter.setBrush(color);
    painter.drawRect(12, 20, 8, 6);
    return QIcon(pixmap);
}

// Icon Lưu như (Save As) - Đĩa mềm với cây bút
inline QIcon createSaveAsIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    // Đĩa mềm
    QPainterPath path;
    path.moveTo(4, 8);
    path.lineTo(22, 8);
    path.lineTo(22, 26);
    path.lineTo(4, 26);
    path.closeSubpath();
    path.moveTo(19, 8);
    path.lineTo(19, 15);
    path.lineTo(7, 15);
    path.lineTo(7, 8);
    painter.drawPath(path);
    painter.setBrush(color);
    painter.drawRect(9, 20, 6, 6);
    
    // Cây bút chì
    painter.setBrush(Qt::NoBrush);
    painter.translate(12, 2);
    QPainterPath pencil;
    pencil.moveTo(12, 4);
    pencil.lineTo(18, 10);
    pencil.lineTo(15, 13);
    pencil.lineTo(9, 7);
    pencil.closeSubpath();
    painter.drawPath(pencil);
    painter.drawLine(15, 13, 16.5, 11.5);
    return QIcon(pixmap);
}


// Icon Cắt (Crop)
inline QIcon createCropIcon(const QColor &color) {
    QPixmap pixmap(32, 32);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    setupPainter(painter, color);

    QPainterPath path;
    path.moveTo(6, 2);
    path.lineTo(6, 26);
    path.lineTo(30, 26);

    path.moveTo(2, 6);
    path.lineTo(26, 6);
    path.lineTo(26, 30);
    
    painter.drawPath(path);
    return QIcon(pixmap);
}

}

#endif // ICONFACTORY_H
