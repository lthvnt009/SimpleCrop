#ifndef PHOTOEDITORVIEW_H
#define PHOTOEDITORVIEW_H

#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QTimer>

class PhotoEditorView : public QGraphicsView {
    Q_OBJECT

public:
    enum class Mode {
        None,
        Crop
    };

    enum Handle {
        NoHandle, TopLeft, Top, TopRight, Right, BottomRight, Bottom, BottomLeft, Left, Center
    };

    explicit PhotoEditorView(QWidget *parent = nullptr);

    void setPhoto(const QPixmap &pixmap, const QRectF& initialSelection = QRectF());
    void clearView();

    void setMode(Mode mode);
    void setCropAspectRatio(double ratio);
    void setSelection(const QRectF& rect);
    
    QRectF getSelectionInSceneCoords() const;

signals:
    void cropConfirmed();
    void imageDropped(const QString& filePath);
    void selectionChanged(const QRectF& rect);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    // Sửa lỗi: Xóa bỏ khai báo drawBackground không còn được sử dụng
    // void drawBackground(QPainter *painter, const QRectF &rect) override; 
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void updateCursor(const QPoint& pos);
    void moveSelection(const QPointF& delta);
    void resizeSelection(const QPointF& scenePos);
    QRectF getHandleRect(Handle handle) const;
    Handle getHandleAt(const QPoint& pos) const;
    void adjustSelectionToAspectRatio();

    QGraphicsScene *m_scene;
    QGraphicsPixmapItem *m_photoItem;
    
    Mode m_currentMode = Mode::None;
    double m_aspectRatio = 0.0;
    
    QRectF m_selectionRect;
    QTimer *m_antsTimer;
    int m_antsOffset = 0;
    
    bool m_isDragging = false;
    Handle m_activeHandle = NoHandle;
    QPointF m_dragStartPos;
};

#endif // PHOTOEDITORVIEW_H
