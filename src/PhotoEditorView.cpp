#include "PhotoEditorView.h"
#include <QGraphicsItem>
#include <QWheelEvent>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QMimeData>
#include <QPainterPath>
#include <QUrl>

const int HANDLE_SIZE = 10;

PhotoEditorView::PhotoEditorView(QWidget *parent)
    : QGraphicsView(parent), m_photoItem(nullptr) {
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);
    setRenderHint(QPainter::Antialiasing);
    setRenderHint(QPainter::SmoothPixmapTransform);
    setTransformationAnchor(AnchorUnderMouse);
    setResizeAnchor(AnchorViewCenter);
    setDragMode(QGraphicsView::NoDrag);
    setAcceptDrops(true);
    setFocusPolicy(Qt::StrongFocus); 
    setMouseTracking(true);

    // Sửa lỗi: Thêm các cài đặt để khắc phục lỗi vẽ lại giao diện
    // Đặt màu nền cho view để tránh các khoảng đen khi ảnh nhỏ hơn view
    setBackgroundBrush(QBrush(QColor(45, 45, 45)));
    // Buộc view phải vẽ lại toàn bộ mỗi khi cập nhật, tránh để lại "rác" hình ảnh
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);

    // Timer cho hiệu ứng đường kiến bò
    m_antsTimer = new QTimer(this);
    connect(m_antsTimer, &QTimer::timeout, this, [this](){
        m_antsOffset = (m_antsOffset + 1) % 8; 
        if (m_currentMode == Mode::Crop) {
            // Chỉ update vùng viewport để tối ưu hiệu năng
            viewport()->update();
        }
    });
    
    setMode(Mode::Crop);
}

void PhotoEditorView::setPhoto(const QPixmap &pixmap, const QRectF& initialSelection) {
    clearView();
    m_photoItem = new QGraphicsPixmapItem(pixmap);
    m_scene->addItem(m_photoItem);
    setSceneRect(m_photoItem->boundingRect());
    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);
    
    if (!initialSelection.isNull() && initialSelection.isValid()) {
        setSelection(initialSelection);
    }
}

void PhotoEditorView::clearView() {
    m_scene->clear();
    m_photoItem = nullptr;
    m_selectionRect = QRectF();
    viewport()->update();
}

void PhotoEditorView::setMode(Mode mode) {
    m_currentMode = mode;
    m_antsTimer->stop();
    
    if (m_currentMode == Mode::Crop) {
        setDragMode(QGraphicsView::NoDrag);
        setCursor(Qt::CrossCursor);
        if (!m_selectionRect.isEmpty() && m_selectionRect.isValid()) {
            m_antsTimer->start(100);
        }
    } else {
        setDragMode(QGraphicsView::ScrollHandDrag);
        setCursor(Qt::ArrowCursor);
    }
    viewport()->update(); 
}

void PhotoEditorView::setCropAspectRatio(double ratio) {
    m_aspectRatio = ratio;
    if (!m_selectionRect.isEmpty()) {
        adjustSelectionToAspectRatio();
        viewport()->update();
    }
}

void PhotoEditorView::setSelection(const QRectF& rect) {
    if (!m_photoItem) return;
    m_selectionRect = rect.intersected(m_photoItem->boundingRect());
    if (m_selectionRect.isValid()) {
        m_antsTimer->start(100);
    } else {
        m_antsTimer->stop();
    }
    viewport()->update();
}


QRectF PhotoEditorView::getSelectionInSceneCoords() const {
    if (!m_photoItem) return QRectF();
    return m_selectionRect.normalized().intersected(m_photoItem->boundingRect());
}

void PhotoEditorView::mousePressEvent(QMouseEvent *event) {
    if (m_currentMode == Mode::Crop && event->button() == Qt::LeftButton) {
        m_dragStartPos = mapToScene(event->pos());
        m_activeHandle = getHandleAt(event->pos());
        
        if (m_activeHandle != NoHandle) {
            m_isDragging = true;
        } else {
            m_antsTimer->stop();
            m_selectionRect = QRectF(m_dragStartPos, QSizeF());
            m_isDragging = true;
            m_activeHandle = BottomRight;
        }
    } else {
        QGraphicsView::mousePressEvent(event);
    }
}

void PhotoEditorView::mouseMoveEvent(QMouseEvent *event) {
    if (m_currentMode == Mode::Crop) {
        if (m_isDragging) {
            resizeSelection(mapToScene(event->pos()));
        } else {
            updateCursor(event->pos());
        }
    } else {
        QGraphicsView::mouseMoveEvent(event);
    }
}

void PhotoEditorView::mouseReleaseEvent(QMouseEvent *event) {
    if (m_currentMode == Mode::Crop && event->button() == Qt::LeftButton) {
        m_isDragging = false;
        if (!m_selectionRect.isEmpty() && m_selectionRect.isValid()) {
            m_antsTimer->start(100);
            emit selectionChanged(getSelectionInSceneCoords());
        }
    } else {
        QGraphicsView::mouseReleaseEvent(event);
    }
}

void PhotoEditorView::keyPressEvent(QKeyEvent *event) {
    if (m_currentMode == Mode::Crop && !m_selectionRect.isEmpty()) {
        QPointF delta(0, 0);
        int step = (event->modifiers() & Qt::ShiftModifier) ? 10 : 1;

        switch (event->key()) {
            case Qt::Key_Up:    delta.setY(-step); break;
            case Qt::Key_Down:  delta.setY(step);  break;
            case Qt::Key_Left:  delta.setX(-step); break;
            case Qt::Key_Right: delta.setX(step);  break;
            case Qt::Key_Return:
            case Qt::Key_Enter:
                emit cropConfirmed();
                return;
            case Qt::Key_Escape:
                setSelection(QRectF());
                emit selectionChanged(QRectF());
                return;
            default:
                QGraphicsView::keyPressEvent(event);
                return;
        }

        if (delta != QPointF(0, 0)) {
            moveSelection(delta);
            emit selectionChanged(getSelectionInSceneCoords());
            return;
        }
    }
    
    QGraphicsView::keyPressEvent(event);
}

// Sửa lỗi: Chuyển toàn bộ logic vẽ overlay và vùng chọn vào paintEvent
// để đảm bảo nó được vẽ trên cùng và hoạt động chính xác.
void PhotoEditorView::paintEvent(QPaintEvent *event) {
    // 1. Vẽ nội dung scene (ảnh) trước
    QGraphicsView::paintEvent(event);

    if (m_currentMode != Mode::Crop || !m_photoItem) {
        return;
    }

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing);

    // 2. Vẽ lớp phủ tối màu
    if (!m_selectionRect.isEmpty() && m_selectionRect.isValid()) {
        QPainterPath path;
        // Bắt đầu với toàn bộ vùng nhìn thấy được
        path.addRect(viewport()->rect()); 
        // Sửa lỗi build: Dùng addPolygon thay cho addPath
        path.addPolygon(mapFromScene(m_selectionRect));
        path.setFillRule(Qt::OddEvenFill); // Quy tắc tô màu quan trọng

        painter.setBrush(QColor(0, 0, 0, 150)); // Màu đen, trong suốt
        painter.setPen(Qt::NoPen);
        painter.drawPath(path);
    }

    // 3. Vẽ đường kiến bò và các handle
    if (!m_selectionRect.isNull() && m_selectionRect.isValid()) {
        QRectF viewRect = mapFromScene(m_selectionRect).boundingRect();
        
        painter.setBrush(Qt::NoBrush);

        QPen outlinePen(Qt::black, 1);
        painter.setPen(outlinePen);
        painter.drawRect(viewRect);

        QPen antsPen(Qt::white, 1, Qt::CustomDashLine);
        antsPen.setDashPattern({4, 4});
        antsPen.setDashOffset(m_antsOffset);
        painter.setPen(antsPen);
        painter.drawRect(viewRect);
        
        painter.setBrush(Qt::white);
        painter.setPen(QPen(Qt::black, 1));
        for (int i = TopLeft; i <= Left; ++i) {
            painter.drawRect(getHandleRect(static_cast<Handle>(i)));
        }
    }
}


void PhotoEditorView::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasUrls()) event->acceptProposedAction();
}

void PhotoEditorView::dropEvent(QDropEvent *event) {
    const QMimeData* mimeData = event->mimeData();
    if (mimeData->hasUrls()) {
        QList<QUrl> urls = mimeData->urls();
        if (!urls.isEmpty()) {
            emit imageDropped(urls.first().toLocalFile());
        }
        event->acceptProposedAction();
    }
}

void PhotoEditorView::wheelEvent(QWheelEvent *event) {
    int angle = event->angleDelta().y();
    double scaleFactor = 1.15;
    if (angle > 0) {
        scale(scaleFactor, scaleFactor);
    } else {
        scale(1.0 / scaleFactor, 1.0 / scaleFactor);
    }
}

void PhotoEditorView::updateCursor(const QPoint& pos) {
    Handle handle = getHandleAt(pos);
    if (handle == NoHandle) setCursor(Qt::CrossCursor);
    else if (handle == Center) setCursor(Qt::SizeAllCursor);
    else if (handle == TopLeft || handle == BottomRight) setCursor(Qt::SizeFDiagCursor);
    else if (handle == TopRight || handle == BottomLeft) setCursor(Qt::SizeBDiagCursor);
    else if (handle == Top || handle == Bottom) setCursor(Qt::SizeVerCursor);
    else setCursor(Qt::SizeHorCursor);
}

void PhotoEditorView::moveSelection(const QPointF& sceneDelta) {
    if (!m_photoItem) return;
    
    QRectF newRect = m_selectionRect.translated(sceneDelta);

    QRectF photoBounds = m_photoItem->boundingRect();
    if (newRect.left() < photoBounds.left()) newRect.moveLeft(photoBounds.left());
    if (newRect.right() > photoBounds.right()) newRect.moveRight(photoBounds.right());
    if (newRect.top() < photoBounds.top()) newRect.moveTop(photoBounds.top());
    if (newRect.bottom() > photoBounds.bottom()) newRect.moveBottom(photoBounds.bottom());

    m_selectionRect = newRect;
    viewport()->update();
}

void PhotoEditorView::resizeSelection(const QPointF& scenePos) {
    if (!m_photoItem) return;
    QRectF newRect = m_selectionRect.normalized();
    
    QPointF constrainedPos = scenePos;
    QRectF photoBounds = m_photoItem->boundingRect();
    constrainedPos.setX(qBound(photoBounds.left(), constrainedPos.x(), photoBounds.right()));
    constrainedPos.setY(qBound(photoBounds.top(), constrainedPos.y(), photoBounds.bottom()));

    switch (m_activeHandle) {
        case Center:
            moveSelection(constrainedPos - m_dragStartPos);
            m_dragStartPos = constrainedPos;
            return;
        case TopLeft: newRect.setTopLeft(constrainedPos); break;
        case Top: newRect.setTop(constrainedPos.y()); break;
        case TopRight: newRect.setTopRight(constrainedPos); break;
        case Right: newRect.setRight(constrainedPos.x()); break;
        case BottomRight: newRect.setBottomRight(constrainedPos); break;
        case Bottom: newRect.setBottom(constrainedPos.y()); break;
        case BottomLeft: newRect.setBottomLeft(constrainedPos); break;
        case Left: newRect.setLeft(constrainedPos.x()); break;
        default: return;
    }
    
    m_selectionRect = newRect.normalized();
    if (m_aspectRatio > 0) {
        adjustSelectionToAspectRatio();
    }
    viewport()->update();
}

QRectF PhotoEditorView::getHandleRect(Handle handle) const {
    QRectF rect = mapFromScene(m_selectionRect).boundingRect();
    QPointF center; 
    switch (handle) {
        case TopLeft: center = rect.topLeft(); break;
        case Top: center = QPointF(rect.center().x(), rect.top()); break;
        case TopRight: center = rect.topRight(); break;
        case Right: center = QPointF(rect.right(), rect.center().y()); break;
        case BottomRight: center = rect.bottomRight(); break;
        case Bottom: center = QPointF(rect.center().x(), rect.bottom()); break;
        case BottomLeft: center = rect.bottomLeft(); break;
        case Left: center = QPointF(rect.left(), rect.center().y()); break;
        case Center: center = rect.center(); break;
        default: return QRectF();
    }
    return QRectF(center - QPointF(HANDLE_SIZE/2.0, HANDLE_SIZE/2.0), QSizeF(HANDLE_SIZE, HANDLE_SIZE));
}

PhotoEditorView::Handle PhotoEditorView::getHandleAt(const QPoint& pos) const {
    if (m_selectionRect.isEmpty()) return NoHandle;
    for (int i = TopLeft; i <= Left; ++i) {
        if (getHandleRect(static_cast<Handle>(i)).contains(pos)) {
            return static_cast<Handle>(i);
        }
    }
    if (mapFromScene(m_selectionRect).boundingRect().contains(pos)) return Center;
    return NoHandle;
}

void PhotoEditorView::adjustSelectionToAspectRatio() {
    if (m_aspectRatio <= 0) return;

    QRectF rect = m_selectionRect;
    qreal currentRatio = rect.width() / rect.height();

    if (currentRatio > m_aspectRatio) {
        qreal newWidth = rect.height() * m_aspectRatio;
        if (m_activeHandle == TopLeft || m_activeHandle == Left || m_activeHandle == BottomLeft) {
            rect.setLeft(rect.right() - newWidth);
        } else {
            rect.setRight(rect.left() + newWidth);
        }
    } else {
        qreal newHeight = rect.width() / m_aspectRatio;
        if (m_activeHandle == TopLeft || m_activeHandle == Top || m_activeHandle == TopRight) {
            rect.setTop(rect.bottom() - newHeight);
        } else {
            rect.setBottom(rect.top() + newHeight);
        }
    }
    m_selectionRect = rect;
}
