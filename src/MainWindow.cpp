#include "MainWindow.h"
#include "IconFactory.h"
#include <QApplication>
#include <QToolBar>
#include <QLabel>
#include <QPushButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QtConcurrent/QtConcurrent>
#include <QStyle>
#include <QFontMetrics>
#include <QIntValidator>
#include <QVBoxLayout>
#include <QStatusBar>
#include <QWidget>

const int THUMBNAIL_SIZE = 80;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Advanced Crop App");
    setMinimumSize(1280, 768);
    // Sửa lỗi: Đổi màu icon chương trình thành màu đen để thấy rõ trên nền sáng
    setWindowIcon(IconFactory::createCropIcon(Qt::black));

    createUI();
    createActions();
    createMainToolbar(); 
    createConnections();

    loadSettings();
    updateActions();
}

MainWindow::~MainWindow()
{
    delete m_settings;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    saveSettings();
    QMainWindow::closeEvent(event);
}

void MainWindow::createUI()
{
    m_directoryView = new QTreeView(this);
    m_dirModel = new QFileSystemModel(this);
    m_dirModel->setRootPath(QDir::rootPath());
    m_dirModel->setFilter(QDir::Dirs | QDir::NoDotAndDotDot);
    m_directoryView->setModel(m_dirModel);
    m_directoryView->setHeaderHidden(true);
    for (int i = 1; i < m_dirModel->columnCount(); ++i) {
        m_directoryView->hideColumn(i);
    }

    m_thumbnailList = new DraggableThumbnailList(this);
    m_thumbnailList->setViewMode(QListWidget::IconMode);
    m_thumbnailList->setIconSize(QSize(THUMBNAIL_SIZE, THUMBNAIL_SIZE));
    m_thumbnailList->setResizeMode(QListWidget::Adjust);
    m_thumbnailList->setSpacing(10);
    m_thumbnailList->setSelectionMode(QAbstractItemView::SingleSelection);

    m_leftSplitter = new QSplitter(Qt::Vertical, this);
    m_leftSplitter->addWidget(m_directoryView);
    m_leftSplitter->addWidget(m_thumbnailList);
    m_leftSplitter->setSizes({200, 500});

    m_photoView = new PhotoEditorView(this);

    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    m_mainSplitter->addWidget(m_leftSplitter);
    m_photoView->setMinimumWidth(600);
    m_mainSplitter->addWidget(m_photoView);
    m_mainSplitter->setSizes({250, 950});

    setCentralWidget(m_mainSplitter);
    
    statusBar()->show();
}

void MainWindow::createActions()
{
    QColor iconColor = palette().color(QPalette::WindowText);

    m_openDirAct = new QAction(style()->standardIcon(QStyle::SP_DirOpenIcon), "Mở Thư mục", this);
    m_openDirAct->setShortcut(QKeySequence::Open);
    m_openDirAct->setToolTip("Mở một thư mục chứa ảnh (Ctrl+O)");

    m_saveAct = new QAction(IconFactory::createSaveIcon(iconColor), "Lưu...", this);
    m_saveAct->setShortcut(QKeySequence::Save);
    m_saveAct->setToolTip("Lưu ảnh (Ctrl+S)");
    
    m_undoAct = new QAction(style()->standardIcon(QStyle::SP_ArrowBack), "Undo", this);
    m_undoAct->setShortcut(QKeySequence::Undo);
    m_undoAct->setToolTip("Hoàn tác (Ctrl+Z)");

    m_redoAct = new QAction(style()->standardIcon(QStyle::SP_ArrowForward), "Redo", this);
    m_redoAct->setShortcut(QKeySequence::Redo);
    m_redoAct->setToolTip("Làm lại (Ctrl+Y)");
}

void MainWindow::createMainToolbar()
{
    QToolBar *mainToolBar = addToolBar("Main Toolbar");
    mainToolBar->setIconSize(QSize(24, 24));
    mainToolBar->setMovable(false);
    mainToolBar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);

    // Thêm các nút chức năng bên trái
    mainToolBar->addAction(m_openDirAct);
    mainToolBar->addAction(m_saveAct);
    mainToolBar->addAction(m_undoAct);
    mainToolBar->addAction(m_redoAct);

    // Sửa lỗi: Thêm một "spacer" để đẩy panel Cắt sang phải
    QWidget* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    mainToolBar->addWidget(spacer);

    // Thêm panel Cắt vào bên phải
    mainToolBar->addWidget(createCropPanel());
}

QWidget* MainWindow::createCropPanel() {
    QWidget *panel = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout(panel);
    layout->setContentsMargins(10, 2, 10, 2);
    m_cropRatioGroup = new QButtonGroup(this);

    QRadioButton* freeRatio = new QRadioButton("Tự do");
    QRadioButton* ratio11 = new QRadioButton("1:1");
    QRadioButton* ratio43 = new QRadioButton("4:3");
    QRadioButton* ratio169 = new QRadioButton("16:9");
    QRadioButton* customRatio = new QRadioButton("Tùy chỉnh");

    m_cropRatioGroup->addButton(freeRatio, 0);
    m_cropRatioGroup->addButton(ratio11, 1);
    m_cropRatioGroup->addButton(ratio43, 2);
    m_cropRatioGroup->addButton(ratio169, 3);
    m_cropRatioGroup->addButton(customRatio, 4);

    ratio169->setChecked(true);

    layout->addWidget(new QLabel("<b>Cắt ảnh:</b>"));
    layout->addWidget(freeRatio);
    layout->addWidget(ratio11);
    layout->addWidget(ratio43);
    layout->addWidget(ratio169);
    layout->addWidget(customRatio);

    m_customCropInputsWidget = new QWidget();
    QHBoxLayout* customLayout = new QHBoxLayout(m_customCropInputsWidget);
    customLayout->setContentsMargins(0,0,0,0);

    m_customRatioRadio = new QRadioButton("Tỉ lệ:");
    m_customRatioWidthEdit = new QLineEdit("16");
    m_customRatioWidthEdit->setValidator(new QIntValidator(1, 9999, this));
    m_customRatioWidthEdit->setMaximumWidth(40);
    m_customRatioHeightEdit = new QLineEdit("9");
    m_customRatioHeightEdit->setValidator(new QIntValidator(1, 9999, this));
    m_customRatioHeightEdit->setMaximumWidth(40);

    m_customDimRadio = new QRadioButton("Kích thước:");
    m_customDimWidthEdit = new QLineEdit("1920");
    m_customDimWidthEdit->setValidator(new QIntValidator(1, 99999, this));
    m_customDimWidthEdit->setMaximumWidth(50);
    m_customDimHeightEdit = new QLineEdit("1080");
    m_customDimHeightEdit->setValidator(new QIntValidator(1, 99999, this));
    m_customDimHeightEdit->setMaximumWidth(50);

    m_customRatioRadio->setChecked(true);

    customLayout->addWidget(m_customRatioRadio);
    customLayout->addWidget(m_customRatioWidthEdit);
    customLayout->addWidget(new QLabel(":"));
    customLayout->addWidget(m_customRatioHeightEdit);
    customLayout->addSpacing(20);
    customLayout->addWidget(m_customDimRadio);
    customLayout->addWidget(m_customDimWidthEdit);
    customLayout->addWidget(new QLabel("x"));
    customLayout->addWidget(m_customDimHeightEdit);

    m_customCropInputsWidget->setVisible(false);
    layout->addWidget(m_customCropInputsWidget);

    layout->addStretch();
    QPushButton *applyBtn = new QPushButton("Áp dụng Cắt");
    applyBtn->setToolTip("Bạn cũng có thể nhấn Enter để áp dụng");
    layout->addWidget(applyBtn);

    connect(m_cropRatioGroup, QOverload<int>::of(&QButtonGroup::idClicked), this, &MainWindow::onCropRatioSelected);
    connect(applyBtn, &QPushButton::clicked, this, &MainWindow::applyCropFromView);

    return panel;
}

void MainWindow::createConnections()
{
    connect(m_directoryView->selectionModel(), &QItemSelectionModel::currentChanged, this, &MainWindow::onDirectorySelected);
    connect(m_thumbnailList, &QListWidget::itemClicked, this, &MainWindow::onThumbnailSelected);
    connect(&m_thumbnailWatcher, &QFutureWatcher<void>::finished, this, &MainWindow::onThumbnailGenerationFinished);
    
    connect(m_openDirAct, &QAction::triggered, this, &MainWindow::openDirectory);
    connect(m_saveAct, &QAction::triggered, this, &MainWindow::showSaveDialog);
    connect(m_undoAct, &QAction::triggered, this, &MainWindow::undo);
    connect(m_redoAct, &QAction::triggered, this, &MainWindow::redo);
    
    connect(m_photoView, &PhotoEditorView::cropConfirmed, this, &MainWindow::applyCropFromView);
    connect(m_photoView, &PhotoEditorView::imageDropped, this, &MainWindow::onImageDropped);
    connect(m_photoView, &PhotoEditorView::selectionChanged, this, &MainWindow::onSelectionChanged);
}

void MainWindow::openImage(const QString& filePath) {
    if (filePath.isEmpty() || !QFile::exists(filePath)) return;

    m_currentImagePath = filePath;
    m_currentMat = ImageProcessor::loadImageFromPath(m_currentImagePath);
    
    m_undoStack.clear();
    m_redoStack.clear();
    
    if (!m_currentMat.empty()) {
        m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat), m_lastSelection);
        onCropRatioSelected(m_cropRatioGroup->checkedId());
    } else {
        QMessageBox::warning(this, "Lỗi", "Không thể mở ảnh: " + m_currentImagePath);
        m_currentImagePath.clear();
        m_photoView->clearView();
    }
    updateActions();
}

void MainWindow::showSaveDialog() {
    if (m_currentMat.empty()) return;

    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Lưu ảnh");
    msgBox.setText("Lưu các thay đổi của bạn?");
    msgBox.setIcon(QMessageBox::Question);

    QPushButton *saveButton = msgBox.addButton("Lưu (Ghi đè)", QMessageBox::AcceptRole);
    saveButton->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_S));

    QPushButton *saveAsButton = msgBox.addButton("Lưu như...", QMessageBox::ActionRole);
    saveAsButton->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));

    QPushButton *cancelButton = msgBox.addButton("Hủy", QMessageBox::RejectRole);
    cancelButton->setShortcut(QKeySequence(Qt::Key_Escape));

    msgBox.setDefaultButton(saveButton);
    msgBox.exec();

    if (msgBox.clickedButton() == saveButton) {
        performSave();
    } else if (msgBox.clickedButton() == saveAsButton) {
        saveAs();
    }
}


void MainWindow::performSave() {
    if (m_currentImagePath.isEmpty()) {
        saveAs();
        return;
    }

    bool result = cv::imwrite(m_currentImagePath.toStdString(), m_currentMat);
    if (!result) {
        statusBar()->showMessage("Lỗi: Không thể lưu ảnh.", 3000);
    } else {
        statusBar()->showMessage("Đã lưu ảnh thành công!", 3000);
    }
}

void MainWindow::saveAs()
{
    if (m_currentMat.empty()) {
        QMessageBox::information(this, "Thông báo", "Không có gì để lưu.");
        return;
    }

    QString filePath = QFileDialog::getSaveFileName(this, "Lưu ảnh", QDir::homePath(), "PNG (*.png);;JPEG (*.jpg *.jpeg);;BMP (*.bmp)");
    if (filePath.isEmpty()) return;

    bool result = cv::imwrite(filePath.toStdString(), m_currentMat);

    if (!result) {
        statusBar()->showMessage("Lỗi: Không thể lưu ảnh.", 3000);
    } else {
        statusBar()->showMessage("Đã lưu ảnh tại: " + filePath, 3000);
        m_currentImagePath = filePath;
        updateActions();
    }
}

void MainWindow::loadSettings()
{
    m_settings = new QSettings("MyCompany", "AdvancedCropApp", this);
    restoreGeometry(m_settings->value("geometry").toByteArray());
    restoreState(m_settings->value("windowState").toByteArray());
    m_mainSplitter->restoreState(m_settings->value("mainSplitter").toByteArray());
    m_leftSplitter->restoreState(m_settings->value("leftSplitter").toByteArray());
    
    m_lastSelection = m_settings->value("lastSelection").toRectF();

    QString lastDir = m_settings->value("lastDirectory", QDir::homePath()).toString();
    QModelIndex index = m_dirModel->index(lastDir);
    if (index.isValid()) {
        m_directoryView->scrollTo(index);
        m_directoryView->setCurrentIndex(index);
        onDirectorySelected(index);
    }
}

void MainWindow::saveSettings()
{
    m_settings->setValue("geometry", saveGeometry());
    m_settings->setValue("windowState", saveState());
    m_settings->setValue("mainSplitter", m_mainSplitter->saveState());
    m_settings->setValue("leftSplitter", m_leftSplitter->saveState());
    QModelIndex currentIndex = m_directoryView->currentIndex();
    if (currentIndex.isValid()) {
        m_settings->setValue("lastDirectory", m_dirModel->filePath(currentIndex));
    }
    
    if (m_lastSelection.isValid()) {
        m_settings->setValue("lastSelection", m_lastSelection);
    }
}

void MainWindow::loadThumbnails(const QString &path)
{
    if (m_thumbnailWatcher.isRunning()) {
        m_thumbnailWatcher.cancel();
        m_thumbnailWatcher.waitForFinished();
    }

    m_thumbnailList->clear();
    QDir directory(path);
    QStringList filters;
    filters << "*.jpg" << "*.jpeg" << "*.png" << "*.bmp" << "*.gif";
    QStringList imageFiles = directory.entryList(filters, QDir::Files);

    if (imageFiles.isEmpty()) return;

    QFuture<void> future = QtConcurrent::run([this, path, imageFiles]() {
        QFontMetrics fm(m_thumbnailList->font());
        for (const QString &fileName : imageFiles) {
            if (m_thumbnailWatcher.isCanceled()) break;
            
            QString filePath = path + "/" + fileName;
            QPixmap thumbnail;

            if (m_thumbnailCache.contains(filePath)) {
                thumbnail = m_thumbnailCache.value(filePath);
            } else {
                QImage img(filePath);
                if (!img.isNull()) {
                    QImage scaledImg = img.scaled(THUMBNAIL_SIZE, THUMBNAIL_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                    thumbnail = QPixmap::fromImage(scaledImg);
                    m_thumbnailCache[filePath] = thumbnail;
                }
            }

            if (thumbnail.isNull()) continue;
            
            QString elidedText = fm.elidedText(fileName, Qt::ElideRight, THUMBNAIL_SIZE);

            QMetaObject::invokeMethod(this, [this, elidedText, filePath, thumbnail]() {
                QListWidgetItem *item = new QListWidgetItem(QIcon(thumbnail), elidedText);
                item->setData(Qt::UserRole, filePath);
                m_thumbnailList->addItem(item);
            }, Qt::QueuedConnection);
        }
    });

    m_thumbnailWatcher.setFuture(future);
}

void MainWindow::onDirectorySelected(const QModelIndex &index)
{
    QString path = m_dirModel->filePath(index);
    loadThumbnails(path);
}

void MainWindow::onThumbnailSelected(QListWidgetItem *item)
{
    openImage(item->data(Qt::UserRole).toString());
}

void MainWindow::onImageDropped(const QString& filePath)
{
    openImage(filePath);
}

void MainWindow::onThumbnailGenerationFinished()
{
}

void MainWindow::openDirectory()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Chọn thư mục", QDir::homePath());
    if (!dir.isEmpty()) {
        QModelIndex index = m_dirModel->index(dir);
        if (index.isValid()) {
            m_directoryView->scrollTo(index);
            m_directoryView->setCurrentIndex(index);
            onDirectorySelected(index);
        }
    }
}

void MainWindow::pushToUndoStack() {
    if (!m_currentMat.empty()) {
        m_undoStack.push(m_currentMat.clone());
        m_redoStack.clear();
        updateActions();
    }
}

void MainWindow::updateActions() {
    bool hasImage = !m_currentMat.empty();
    m_saveAct->setEnabled(hasImage);
    m_undoAct->setEnabled(!m_undoStack.isEmpty());
    m_redoAct->setEnabled(!m_redoStack.isEmpty());
}

void MainWindow::undo() {
    if (m_undoStack.isEmpty()) return;
    m_redoStack.push(m_currentMat.clone());
    m_currentMat = m_undoStack.pop();
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat), m_lastSelection);
    updateActions();
}

void MainWindow::redo() {
    if (m_redoStack.isEmpty()) return;
    m_undoStack.push(m_currentMat.clone());
    m_currentMat = m_redoStack.pop();
    m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat), m_lastSelection);
    updateActions();
}


void MainWindow::applyCropFromView()
{
    if (m_currentMat.empty()) return;

    QRectF selectionRect = m_photoView->getSelectionInSceneCoords();
    if (selectionRect.isEmpty() || !selectionRect.isValid()) {
        QMessageBox::information(this, "Thông báo", "Vui lòng chọn một vùng để cắt.");
        return;
    }
    
    pushToUndoStack();
    
    cv::Rect roi(selectionRect.x(), selectionRect.y(), selectionRect.width(), selectionRect.height());
    cv::Mat croppedMat = ImageProcessor::crop(m_currentMat, roi);

    if (!croppedMat.empty()) {
        m_currentMat = croppedMat.clone();
        m_photoView->setPhoto(ImageProcessor::cvMatToQPixmap(m_currentMat));
        m_photoView->setSelection(QRectF(0, 0, m_currentMat.cols, m_currentMat.rows));
        onSelectionChanged(m_photoView->getSelectionInSceneCoords());
    } else {
        QMessageBox::warning(this, "Lỗi", "Không thể cắt ảnh. Vùng chọn có thể nằm ngoài ảnh.");
        m_undoStack.pop();
    }
    
    updateActions();
}

void MainWindow::onCropRatioSelected(int id) {
    if (m_currentMat.empty()) {
        return;
    }

    m_customCropInputsWidget->setVisible(id == 4);

    double ratio = 0.0;
    switch(id) {
        case 0: ratio = 0.0; break;
        case 1: ratio = 1.0; break;
        case 2: ratio = 4.0 / 3.0; break;
        case 3: ratio = 16.0 / 9.0; break;
        case 4: {
            if (m_customRatioRadio->isChecked()) {
                double w = m_customRatioWidthEdit->text().toDouble();
                double h = m_customRatioHeightEdit->text().toDouble();
                if (h > 0) ratio = w / h;
            } else {
                double w = m_customDimWidthEdit->text().toDouble();
                double h = m_customDimHeightEdit->text().toDouble();
                 if (h > 0) ratio = w / h;
            }
            break;
        }
    }
    
    m_photoView->setCropAspectRatio(ratio);
    m_photoView->setFocus();
}

void MainWindow::onSelectionChanged(const QRectF& rect) {
    if (rect.isValid()) {
        m_lastSelection = rect;
    }
}
