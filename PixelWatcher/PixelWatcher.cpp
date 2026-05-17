#include "PixelWatcher.h"
#include <QDir>
#include <QKeyEvent>
#include <algorithm>
#include <shlwapi.h>
#pragma comment(lib, "shlwapi.lib")

const QString PixelWatcher::APP_VERSION = "v3.0.0 (May 17 2026)";

PixelWatcher::PixelWatcher(QWidget* parent)
    : QMainWindow(parent)
    , m_doc(new ImageDocument())
    , m_viewWidget(new ImageViewWidget())
    , m_roiSelector(new RoiSelector(m_viewWidget))
    , m_comparePanel(new ComparePanel())
    , m_shotPanel(new ImageShot())
    , m_refDoc(new ImageDocument())
    , m_cmpDoc(new ImageDocument())
    , m_prevBtn(nullptr)
    , m_nextBtn(nullptr)
    , m_statsLabel(nullptr)
{
    ui.setupUi(this);

    // Replace the placeholder widget in ui.page with our ImageViewWidget
    QLayout* pageLayout = ui.page->layout();
    if (pageLayout) {
        QLayoutItem* item = pageLayout->takeAt(0);
        if (item) {
            if (item->widget())
                delete item->widget();
            delete item;
        }
        pageLayout->addWidget(m_viewWidget);
    }

    m_viewWidget->setRoiSelector(m_roiSelector);

    // Replace the contents of ui.page_2 with ComparePanel
    QLayout* page2Layout = ui.page_2->layout();
    if (page2Layout) {
        QLayoutItem* child;
        while ((child = page2Layout->takeAt(0)) != nullptr) {
            if (child->widget()) {
                child->widget()->hide();
                delete child->widget();
            }
            delete child;
        }
        delete page2Layout;
    }
    QVBoxLayout* newPage2Layout = new QVBoxLayout(ui.page_2);
    newPage2Layout->setContentsMargins(0, 0, 0, 0);
    newPage2Layout->addWidget(m_comparePanel);

    // Enable mouse tracking
    setMouseTracking(true);
    ui.centralWidget->setMouseTracking(true);
    ui.stackedWidget->setMouseTracking(true);
    ui.page->setMouseTracking(true);

    // ---- 创建单图模式浮层控件（作为 ui.page 的子控件） ----

    // 导航按钮（初始样式，尺寸在 updateOverlayPositions 中动态设置）
    m_prevBtn = new QPushButton(ui.page);
    m_nextBtn = new QPushButton(ui.page);
    m_prevBtn->setText(QChar(0x25C0));  // ◀
    m_nextBtn->setText(QChar(0x25B6));  // ▶

    m_prevBtn->setCursor(Qt::PointingHandCursor);
    m_nextBtn->setCursor(Qt::PointingHandCursor);

    // 灰度统计信息标签（初始样式，字体在 updateOverlayPositions 中动态设置）
    m_statsLabel = new QLabel(ui.page);
    m_statsLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_statsLabel->setStyleSheet(
        "QLabel {"
        "  background-color: rgba(0, 0, 0, 160);"
        "  color: rgb(220, 220, 220);"
        "  border-radius: 4px;"
        "  padding: 6px;"
        "  font-family: 'Microsoft YaHei';"
        "  font-size: 9pt;"
        "}");

    // Connect menu/toolbar actions
    connect(ui.action_open, &QAction::triggered, this, &PixelWatcher::OpenPic);
    connect(ui.action_prev, &QAction::triggered, this, [this]() {
        if (m_currentIndex > 0 && !m_folderImages.isEmpty()) {
            m_currentIndex--;
            m_filename = m_folderImages[m_currentIndex];
            InitViewer();
            updateSizeInfo();
        }
    });
    connect(ui.action_next, &QAction::triggered, this, [this]() {
        if (m_currentIndex < m_folderImages.size() - 1 && !m_folderImages.isEmpty()) {
            m_currentIndex++;
            m_filename = m_folderImages[m_currentIndex];
            InitViewer();
            updateSizeInfo();
        }
    });
    // Connect overlay navigation buttons
    connect(m_prevBtn, &QPushButton::clicked, ui.action_prev, &QAction::trigger);
    connect(m_nextBtn, &QPushButton::clicked, ui.action_next, &QAction::trigger);

    connect(ui.action_center, &QAction::triggered, this, [this]() {
        m_viewWidget->fitToView();
    });
    connect(ui.action_shot, &QAction::triggered, this, &PixelWatcher::enterScreenshotMode);
    connect(ui.action_cmp, &QAction::triggered, this, &PixelWatcher::enterCompareMode);
    connect(ui.action_about, &QAction::triggered, this, []() {
        About* about = new About;
        about->setAttribute(Qt::WA_DeleteOnClose);
        about->show();
    });

    // Connect ImageViewWidget signals to status bar
    connect(m_viewWidget, &ImageViewWidget::mouseWorldPosChanged,
            this, &PixelWatcher::updatePosInfo);
    connect(m_viewWidget, &ImageViewWidget::scaleChanged,
            this, &PixelWatcher::updateScaleInfo);

    // Connect ROI selector signals
    connect(m_roiSelector, &RoiSelector::selectionFinished,
            this, [this](const QRect& rect) {
                m_shotPanel->setRect(rect);
                m_viewWidget->update();
            });

    // Connect ImageShot panel signals
    connect(m_shotPanel, &ImageShot::endShot, this, &PixelWatcher::endShotting);
    connect(m_shotPanel, &ImageShot::savePic, this, &PixelWatcher::savePicture);
    connect(m_shotPanel, &ImageShot::reset, this, &PixelWatcher::resetShot);
    connect(m_shotPanel, &ImageShot::sig_modify, this, &PixelWatcher::modifyShot);

    // Connect ComparePanel signals
    connect(m_comparePanel, &ComparePanel::backRequested, this, [this]() {
        enterNormalMode();
    });
    connect(m_comparePanel, &ComparePanel::openRefRequested, this, &PixelWatcher::OnBtOpen1Clicked);
    connect(m_comparePanel, &ComparePanel::openCmpRequested, this, &PixelWatcher::OnBtOpen2Clicked);

    // Connect compare panel view signals to status bar
    connect(m_comparePanel->refView(), &ImageViewWidget::mouseWorldPosChanged,
            this, &PixelWatcher::updatePosInfo);
    connect(m_comparePanel->refView(), &ImageViewWidget::scaleChanged,
            this, &PixelWatcher::updateScaleInfo);
    connect(m_comparePanel->cmpView(), &ImageViewWidget::mouseWorldPosChanged,
            this, &PixelWatcher::updatePosInfo);
    connect(m_comparePanel->cmpView(), &ImageViewWidget::scaleChanged,
            this, &PixelWatcher::updateScaleInfo);

    // Initialize（先初始化状态栏，再初始化视图——InitViewer 中会调用 updateScaleInfo）
    InitStatusBar();
    InitViewer();

    // 菜单栏和工具栏字体调大
    ui.menuBar->setStyleSheet("QMenuBar { font-size: 18px; } QMenuBar::item { font-size: 18px; } QMenu { font-size: 18px; }");
    ui.mainToolBar->setStyleSheet("QToolBar { font-size: 18px; }");

    // 窗口标题栏字体调大一倍
    setStyleSheet("QMainWindow { font-size: 20px; }");
}

void PixelWatcher::openFile(const QString& filename)
{
    if (!filename.isEmpty()) {
        m_filename = filename;
        scanFolderImages();
        InitViewer();
        updateSizeInfo();
    }
}

void PixelWatcher::scanFolderImages()
{
    m_folderImages.clear();
    m_currentIndex = -1;

    QFileInfo fi(m_filename);
    QDir dir = fi.absoluteDir();

    // 支持的图像格式后缀
    static const QStringList imageFilters = {
        QStringLiteral("*.png"), QStringLiteral("*.bmp"),
        QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"),
        QStringLiteral("*.tif"), QStringLiteral("*.tiff"),
        QStringLiteral("*.gif"), QStringLiteral("*.webp"),
        QStringLiteral("*.ico"), QStringLiteral("*.icns"),
        QStringLiteral("*.tga"), QStringLiteral("*.wbmp")
    };

    // 获取文件夹中所有图像文件（不排序，后面用 Windows 自然排序）
    QFileInfoList entries = dir.entryInfoList(imageFilters, QDir::Files, QDir::NoSort);

    // 使用 Windows 资源管理器的自然排序（StrCmpLogicalW）
    std::sort(entries.begin(), entries.end(), [](const QFileInfo& a, const QFileInfo& b) {
        return StrCmpLogicalW(
            reinterpret_cast<LPCWSTR>(a.fileName().utf16()),
            reinterpret_cast<LPCWSTR>(b.fileName().utf16())
        ) < 0;
    });

    const QString absPath = fi.absoluteFilePath();

    for (int i = 0; i < entries.size(); ++i) {
        m_folderImages.append(entries[i].absoluteFilePath());
        if (entries[i].absoluteFilePath() == absPath) {
            m_currentIndex = i;
        }
    }
}

void PixelWatcher::keyPressEvent(QKeyEvent* event)
{
    if (m_currentIndex >= 0 && !m_folderImages.isEmpty()) {
        if (event->key() == Qt::Key_Left) {
            if (m_currentIndex > 0) {
                m_currentIndex--;
                m_filename = m_folderImages[m_currentIndex];
                InitViewer();
                updateSizeInfo();
            }
            return;
        } else if (event->key() == Qt::Key_Right) {
            if (m_currentIndex < m_folderImages.size() - 1) {
                m_currentIndex++;
                m_filename = m_folderImages[m_currentIndex];
                InitViewer();
                updateSizeInfo();
            }
            return;
        }
    }

    QMainWindow::keyPressEvent(event);
}

void PixelWatcher::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);
    if (m_doc && !m_doc->isNull()) {
        m_viewWidget->fitToView();
        updateScaleInfo(m_viewWidget->transform().scale());
    }
    updateOverlayPositions();
}

void PixelWatcher::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    updateOverlayPositions();
}

PixelWatcher::~PixelWatcher()
{
    delete m_doc;
    delete m_refDoc;
    delete m_cmpDoc;
    delete m_roiSelector;
    delete m_shotPanel;
}

void PixelWatcher::InitViewer()
{
    ui.stackedWidget->setCurrentIndex(0);
    m_roiSelector->setActive(false);

    // 如果没有指定文件名，使用默认测试图片
    if (m_filename.isEmpty())
        m_filename = "lena.bmp";

    m_doc->load(m_filename);
    m_viewWidget->setImageDocument(m_doc);
    m_viewWidget->fitToView();
    updateScaleInfo(m_viewWidget->transform().scale());

    // 设置窗口标题：应用名 - 文件名.后缀
    QFileInfo fi(m_filename);
    setWindowTitle(QStringLiteral("PixelWatcher  —  %1").arg(fi.fileName()));

    // 先显示"计算中..."，让图像先渲染，再异步计算统计信息
    m_statsLabel->setText(QStringLiteral("计算中..."));
    m_statsLabel->adjustSize();

    // 确保浮层可见
    m_prevBtn->show();
    m_nextBtn->show();
    m_statsLabel->show();
    updateOverlayPositions();

    // 延迟一帧计算统计信息，让图像先完成绘制
    QTimer::singleShot(0, this, [this]() {
        updateStatsOverlay();
        updateOverlayPositions();
    });
}

void PixelWatcher::InitStatusBar()
{
    m_sizeLabel    = new QLabel("size", this);
    m_versionLabel = new QLabel("size", this);
    m_posLabel     = new QLabel("pos", this);
    m_scaleLabel   = new QLabel(QString::number(m_viewWidget->transform().scale() * 100) + "%", this);

    m_sizeLabel->setMinimumSize(200, 30);
    m_posLabel->setMinimumSize(400, 30);
    m_scaleLabel->setMinimumSize(200, 30);
    m_sizeLabel->setAlignment(Qt::AlignCenter);
    m_posLabel->setAlignment(Qt::AlignCenter);
    m_scaleLabel->setAlignment(Qt::AlignCenter);

    m_versionLabel->setText(APP_VERSION);

    // 状态栏字体调大一倍
    QString statusStyle = "QLabel { font-size: 16px; }";
    m_sizeLabel->setStyleSheet(statusStyle);
    m_posLabel->setStyleSheet(statusStyle);
    m_scaleLabel->setStyleSheet(statusStyle);
    m_versionLabel->setStyleSheet(statusStyle);
    ui.statusBar->setStyleSheet("QStatusBar { font-size: 16px; }");

    ui.statusBar->addPermanentWidget(m_versionLabel);
    ui.statusBar->addWidget(m_posLabel);
    ui.statusBar->addWidget(m_scaleLabel);
    ui.statusBar->addWidget(m_sizeLabel);
}

void PixelWatcher::updateOverlayPositions()
{
    QRect pageRect = ui.page->rect();
    int w = pageRect.width();
    int h = pageRect.height();

    if (w <= 0 || h <= 0) return;

    // 基于窗口短边的缩放因子，以 800px 为基准
    double scaleFactor = qMax(0.7, qMin(2.0, qMin(w, h) / 800.0));

    // ---- 导航按钮：智能缩放 ----
    int btnSize = qRound(56 * scaleFactor);        // 基础 56px
    int fontSize = qRound(26 * scaleFactor);        // 基础 26px
    int borderRadius = btnSize / 2;
    int margin = qRound(20 * scaleFactor);          // 两按钮间距的一半
    int bottomOffset = qRound(56 * scaleFactor);    // 距底部距离

    QString btnStyle =
        "QPushButton {"
        "  background-color: rgba(0, 0, 0, 120);"
        "  color: white;"
        "  border: none;"
        "  border-radius: %1px;"
        "  font-size: %2px;"
        "  min-width: %3px;"
        "  max-width: %3px;"
        "  min-height: %3px;"
        "  max-height: %3px;"
        "}"
        "QPushButton:hover {"
        "  background-color: rgba(0, 0, 0, 180);"
        "}"
        "QPushButton:pressed {"
        "  background-color: rgba(0, 0, 0, 220);"
        "}";
    QString dynamicBtnStyle = btnStyle
        .arg(borderRadius)
        .arg(fontSize)
        .arg(btnSize);

    m_prevBtn->setStyleSheet(dynamicBtnStyle);
    m_nextBtn->setStyleSheet(dynamicBtnStyle);

    int centerX = w / 2;
    int bottomY = h - bottomOffset;
    m_prevBtn->move(centerX - btnSize - margin, bottomY - btnSize / 2);
    m_nextBtn->move(centerX + margin, bottomY - btnSize / 2);

    // ---- 统计信息标签：智能缩放字体 ----
    int statsFontSize = qMax(8, qRound(9 * scaleFactor));  // 基础 9pt，最小 8pt
    int statsPadding = qMax(4, qRound(6 * scaleFactor));
    int statsBorderRadius = qMax(2, qRound(4 * scaleFactor));
    int statsMargin = qMax(4, qRound(8 * scaleFactor));

    QString statsStyle =
        "QLabel {"
        "  background-color: rgba(0, 0, 0, 160);"
        "  color: rgb(220, 220, 220);"
        "  border-radius: %1px;"
        "  padding: %2px;"
        "  font-family: 'Microsoft YaHei';"
        "  font-size: %3pt;"
        "}";
    m_statsLabel->setStyleSheet(statsStyle
        .arg(statsBorderRadius)
        .arg(statsPadding)
        .arg(statsFontSize));

    m_statsLabel->adjustSize();
    int statsX = w - m_statsLabel->width() - statsMargin;
    int statsY = h - m_statsLabel->height() - statsMargin;
    m_statsLabel->move(statsX, statsY);
}

void PixelWatcher::updateStatsOverlay()
{
    if (!m_doc || m_doc->isNull()) {
        m_statsLabel->clear();
        return;
    }

    ImageStats stats = m_doc->imageStatistics();
    QString text;

    auto formatChannel = [](const ChannelStats& s) -> QString {
        return QStringLiteral(
            "  最小: %1  最大: %2\n"
            "  均值: %3  标准差: %4")
            .arg(s.minVal).arg(s.maxVal)
            .arg(s.mean, 0, 'f', 2)
            .arg(s.stdDev, 0, 'f', 2);
    };

    if (stats.channelCount == 1) {
        text = QStringLiteral("灰度\n") + formatChannel(stats.gray);
    } else {
        text = QStringLiteral("R\n") + formatChannel(stats.r)
             + QStringLiteral("\nG\n") + formatChannel(stats.g)
             + QStringLiteral("\nB\n") + formatChannel(stats.b);
    }

    m_statsLabel->setText(text);
    m_statsLabel->adjustSize();
}

// ==================== Mode Switching ====================

void PixelWatcher::enterNormalMode()
{
    m_roiSelector->setActive(false);
    m_shotPanel->close();
    ui.stackedWidget->setCurrentIndex(0);
    m_viewWidget->setImageDocument(m_doc);
    m_viewWidget->fitToView();
    updateSizeInfo();

    // 恢复浮层可见
    m_prevBtn->show();
    m_nextBtn->show();
    m_statsLabel->show();
    updateOverlayPositions();
}

void PixelWatcher::enterScreenshotMode()
{
    m_roiSelector->setActive(true);
    m_shotPanel->setParent(this);
    m_shotPanel->setWindowFlags(m_shotPanel->windowFlags() | Qt::Dialog);
    QPoint dis = QPoint(this->geometry().x() + 10,
                        this->geometry().y() + this->height() - m_shotPanel->height() - 38);
    m_shotPanel->move(dis);
    m_shotPanel->show();
}

void PixelWatcher::enterCompareMode()
{
    if (m_doc->isNull()) return;
    m_refDoc->load(m_filename);
    m_cmpDoc->load(m_filename);
    m_comparePanel->setImages(m_refDoc, m_cmpDoc);
    ui.stackedWidget->setCurrentIndex(1);

    // 隐藏浮层（对比界面不需要）
    m_prevBtn->hide();
    m_nextBtn->hide();
    m_statsLabel->hide();
}

// ==================== Status Bar ====================

void PixelWatcher::updatePosInfo(const QString& info)
{
    m_posLabel->setText(info);
}

void PixelWatcher::updateScaleInfo(qreal scale)
{
    m_scaleLabel->setText(QString::number(scale * 100) + "%");
}

void PixelWatcher::updateSizeInfo()
{
    if (!m_doc->isNull()) {
        QString size = QString::number(m_doc->width()) + "*" + QString::number(m_doc->height());
        m_sizeLabel->setText(size);
    }
}

// ==================== Slots ====================

void PixelWatcher::OpenPic()
{
    QString filename = QFileDialog::getOpenFileName(this,
        tr("Open Image"), "",
        tr("Images (*.png *.bmp *.jpg *.jpeg *.tif )"));

    if (!filename.isEmpty()) {
        m_filename = filename;
        scanFolderImages();
        InitViewer();
        updateSizeInfo();
    }
}

void PixelWatcher::endShotting()
{
    m_roiSelector->setActive(false);
    m_viewWidget->update();
}

void PixelWatcher::savePicture()
{
    QRect selRect = m_roiSelector->selectionWorldRect();

    // 校验选区有效性
    if (!selRect.isValid() || selRect.isEmpty()) {
        QMessageBox::warning(this,
            tr("Warning"),
            tr("No valid selection! Please select a region first."));
        return;
    }

    QString saveFilename = QFileDialog::getSaveFileName(this,
        tr("Save Image"), "",
        tr("Images (*.png *.bmp *.jpg *.tif)"));

    if (!saveFilename.isEmpty()) {
        QImage shotted = m_doc->copy(selRect);
        if (shotted.isNull()) {
            QMessageBox::critical(this,
                tr("Error"),
                tr("Failed to copy selected region!"));
            return;
        }
        shotted.save(saveFilename);
    }
}

void PixelWatcher::resetShot()
{
    m_roiSelector->resetSelection();
    m_viewWidget->update();
}

void PixelWatcher::modifyShot(QRect rect)
{
    m_roiSelector->setSelection(rect);
    m_viewWidget->update();
}

void PixelWatcher::OnBtOpen1Clicked()
{
    QString filename = QFileDialog::getOpenFileName(this,
        tr("Open Image"), "",
        tr("Images (*.png *.bmp *.jpg *.jpeg *.tif )"));

    if (!filename.isEmpty()) {
        // 先加载到临时文档，校验通过后再替换 m_refDoc
        ImageDocument tempDoc;
        tempDoc.load(filename);

        if (tempDoc.isNull()) {
            QMessageBox::critical(this,
                tr("Warning"),
                tr("Failed to load image!"));
            return;
        }

        if (tempDoc.width() != m_cmpDoc->width()
            || tempDoc.height() != m_cmpDoc->height()
            || tempDoc.channelCount() != m_cmpDoc->channelCount()) {
            QMessageBox::critical(this,
                tr("Warning"),
                tr("Image dimensions do not match!"));
            return;
        }

        m_refDoc->load(filename);
        m_comparePanel->refView()->setImageDocument(m_refDoc);
        m_comparePanel->fitToView();
    }
}

void PixelWatcher::OnBtOpen2Clicked()
{
    QString filename = QFileDialog::getOpenFileName(this,
        tr("Open Image"), "",
        tr("Images (*.png *.bmp *.jpg *.jpeg *.tif )"));

    if (!filename.isEmpty()) {
        // 先加载到临时文档，校验通过后再替换 m_cmpDoc
        ImageDocument tempDoc;
        tempDoc.load(filename);

        if (tempDoc.isNull()) {
            QMessageBox::critical(this,
                tr("Warning"),
                tr("Failed to load image!"));
            return;
        }

        if (m_refDoc->width() != tempDoc.width()
            || m_refDoc->height() != tempDoc.height()
            || m_refDoc->channelCount() != tempDoc.channelCount()) {
            QMessageBox::critical(this,
                tr("Warning"),
                tr("Image dimensions do not match!"));
            return;
        }

        m_cmpDoc->load(filename);
        m_comparePanel->cmpView()->setImageDocument(m_cmpDoc);
        m_comparePanel->fitToView();
    }
}
