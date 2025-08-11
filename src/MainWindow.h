#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFileSystemModel>
#include <QSplitter>
#include <QTreeView>
#include <QListWidget>
#include <QSettings>
#include <QFutureWatcher>
#include <QMap>
#include <QToolBar>
#include <QLineEdit>
#include <QButtonGroup>
#include <QRadioButton>
#include <QMimeData>
#include <QUrl>
#include <QDrag>
#include <QStack>

#include "PhotoEditorView.h"
#include "ImageProcessor.h"

class DraggableThumbnailList : public QListWidget {
    Q_OBJECT
public:
    explicit DraggableThumbnailList(QWidget *parent = nullptr) : QListWidget(parent) {
        setDragEnabled(true);
    }
protected:
    void startDrag(Qt::DropActions supportedActions) override {
        QList<QListWidgetItem*> items = selectedItems();
        if (items.isEmpty()) return;

        QMimeData *mimeData = new QMimeData();
        QList<QUrl> urls;
        QString filePath = items.first()->data(Qt::UserRole).toString();
        if (!filePath.isEmpty()) {
            urls.append(QUrl::fromLocalFile(filePath));
        }
        mimeData->setUrls(urls);

        QDrag *drag = new QDrag(this);
        drag->setMimeData(mimeData);
        drag->setPixmap(items.first()->icon().pixmap(iconSize()));
        drag->exec(supportedActions, Qt::CopyAction);
    }
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    // UI Slots
    void onDirectorySelected(const QModelIndex &index);
    void onThumbnailSelected(QListWidgetItem *item);
    void onThumbnailGenerationFinished();
    void onImageDropped(const QString& filePath);

    // Main Action Slots
    void openDirectory();
    void showSaveDialog(); // Hiển thị hộp thoại Lưu
    void saveAs();
    void undo();
    void redo();
    
    // Functional Panel Slots
    void applyCropFromView();
    void onCropRatioSelected(int id);
    void onSelectionChanged(const QRectF& rect);

private:
    void createUI();
    void createActions();
    void createMainToolbar();
    QWidget* createCropPanel();
    void createConnections();

    void openImage(const QString& filePath);
    void updateActions();
    void pushToUndoStack();
    void performSave(); // Thực hiện hành động lưu (ghi đè)

    void loadSettings();
    void saveSettings();
    void loadThumbnails(const QString &path);
    
    // UI components
    QSplitter *m_mainSplitter;
    QSplitter *m_leftSplitter;
    QTreeView *m_directoryView;
    DraggableThumbnailList *m_thumbnailList;
    PhotoEditorView *m_photoView;

    // Crop Panel Widgets
    QButtonGroup* m_cropRatioGroup;
    QWidget* m_customCropInputsWidget;
    QLineEdit* m_customRatioWidthEdit;
    QLineEdit* m_customRatioHeightEdit;
    QLineEdit* m_customDimWidthEdit;
    QLineEdit* m_customDimHeightEdit;
    QRadioButton* m_customRatioRadio;
    QRadioButton* m_customDimRadio;
    
    // Undo/Redo
    QStack<cv::Mat> m_undoStack;
    QStack<cv::Mat> m_redoStack;

    // Data models
    QFileSystemModel *m_dirModel;
    QSettings *m_settings;
    QString m_currentImagePath;
    cv::Mat m_currentMat;
    
    // Lưu vùng chọn cuối cùng
    QRectF m_lastSelection;
    
    QFutureWatcher<void> m_thumbnailWatcher;
    QMap<QString, QPixmap> m_thumbnailCache;

    // Actions
    QAction *m_openDirAct;
    QAction *m_saveAct;
    QAction *m_undoAct;
    QAction *m_redoAct;
};
#endif // MAINWINDOW_H
