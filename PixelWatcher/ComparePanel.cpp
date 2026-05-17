#include "ComparePanel.h"

// 同步模式按钮样式：粉色背景
const QString ComparePanel::SYNC_STYLE =
    "QPushButton#bt_sync{"
    "background-color: rgb(221,117,161);"
    "border:1px solid red;"
    "border-color: rgb(221,117,161);"
    "color:rgb(255, 255, 255);"
    "}";

// 异步模式按钮样式：深蓝背景
const QString ComparePanel::ASYNC_STYLE =
    "QPushButton#bt_sync{"
    "background-color: rgb(1,39,119);"
    "border:1px solid red;"
    "border-color: rgb(1,39,119);"
    "color:rgb(255, 255, 255);"
    "}";

ComparePanel::ComparePanel(QWidget* parent)
    : QWidget(parent)
{
    setupUi();
}

void ComparePanel::setupUi()
{
    // 主布局：水平排列 → 左视图 + 按钮栏 + 右视图
    QGridLayout* mainLayout = new QGridLayout(this);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // ---- 左侧：参考图像视图（带粉色边框）----
    QGroupBox* refGroup = new QGroupBox();
    refGroup->setStyleSheet(
        "QGroupBox { border: 2px solid; border-color: rgb(221, 117, 161); }");
    refGroup->setTitle(QString());
    QHBoxLayout* refLayout = new QHBoxLayout(refGroup);
    refLayout->setContentsMargins(0, 0, 0, 0);
    m_refView = new ImageViewWidget();
    refLayout->addWidget(m_refView);

    // ---- 右侧：对比图像视图（带深蓝边框）----
    QGroupBox* cmpGroup = new QGroupBox();
    cmpGroup->setStyleSheet(
        "QGroupBox { border: 2px solid; border-color: rgb(1, 39, 119); }");
    cmpGroup->setTitle(QString());
    QHBoxLayout* cmpLayout = new QHBoxLayout(cmpGroup);
    cmpLayout->setContentsMargins(0, 0, 0, 0);
    m_cmpView = new ImageViewWidget();
    cmpLayout->addWidget(m_cmpView);

    // ---- 中间：按钮栏 ----
    QGroupBox* btnGroup = new QGroupBox();
    btnGroup->setStyleSheet("QGroupBox { border: 0px solid; }");
    btnGroup->setTitle(QString());
    QVBoxLayout* btnLayout = new QVBoxLayout(btnGroup);
    btnLayout->setContentsMargins(0, 0, 0, 0);

    // 打开参考图按钮
    m_btOpen1 = new QPushButton(QStringLiteral("打开图片1"));
    m_btOpen1->setObjectName("bt_open1");
    m_btOpen1->setMinimumSize(0, 45);
    m_btOpen1->setStyleSheet(
        "QPushButton#bt_open1{"
        "background-color: rgb(221,117,161);"
        "border:1px solid red;"
        "border-color: rgb(221,117,161);"
        "color:rgb(255, 255, 255);"
        "}");
    QFont btnFont;
    btnFont.setPointSize(10);
    btnFont.setBold(true);
    m_btOpen1->setFont(btnFont);

    // 打开对比图按钮
    m_btOpen2 = new QPushButton(QStringLiteral("打开图片2"));
    m_btOpen2->setObjectName("bt_open2");
    m_btOpen2->setMinimumSize(0, 45);
    m_btOpen2->setStyleSheet(
        "QPushButton#bt_open2{"
        "background-color: rgb(1,39,119);"
        "border:1px solid red;"
        "border-color: rgb(1,39,119);"
        "color:rgb(255, 255, 255);"
        "}");
    m_btOpen2->setFont(btnFont);

    // 同步/异步切换按钮
    m_btSync = new QPushButton(QStringLiteral(" 同步模式"));
    m_btSync->setObjectName("bt_sync");
    m_btSync->setMinimumSize(0, 45);
    m_btSync->setStyleSheet(SYNC_STYLE);
    m_btSync->setFont(btnFont);

    // 返回按钮
    m_btBack = new QPushButton(QStringLiteral("   返回"));
    m_btBack->setObjectName("bt_back");
    m_btBack->setMinimumSize(0, 45);
    m_btBack->setStyleSheet(
        "QPushButton#bt_back{"
        "background-color: rgb(1,39,119);"
        "border:1px solid red;"
        "border-color: rgb(1,39,119);"
        "color:rgb(255, 255, 255);"
        "}");
    m_btBack->setFont(btnFont);

    btnLayout->addWidget(m_btOpen1);
    btnLayout->addWidget(m_btOpen2);
    btnLayout->addWidget(m_btSync);
    btnLayout->addWidget(m_btBack);
    btnLayout->addStretch();

    // 将三个区域添加到网格布局：行拉伸比例 1:3:1，列拉伸比例 7:2:7
    mainLayout->setRowStretch(0, 1);
    mainLayout->setRowStretch(1, 3);
    mainLayout->setRowStretch(2, 1);
    mainLayout->setColumnStretch(0, 7);
    mainLayout->setColumnStretch(1, 2);
    mainLayout->setColumnStretch(2, 7);

    mainLayout->addWidget(refGroup, 1, 0);
    mainLayout->addWidget(btnGroup, 1, 1);
    mainLayout->addWidget(cmpGroup, 1, 2);

    // ---- 连接信号 ----
    connect(m_btBack,  &QPushButton::clicked, this, &ComparePanel::backRequested);
    connect(m_btOpen1, &QPushButton::clicked, this, &ComparePanel::openRefRequested);
    connect(m_btOpen2, &QPushButton::clicked, this, &ComparePanel::openCmpRequested);
    connect(m_btSync,  &QPushButton::clicked, this, &ComparePanel::toggleSyncMode);

    // 连接视图的变换变化信号以实现同步
    // transformChanged 在鼠标拖拽、滚轮缩放、窗口 resize、ROI 右键平移时都会发射
    connect(m_refView, &ImageViewWidget::transformChanged,
            this, &ComparePanel::onRefTransformChanged);
    connect(m_cmpView, &ImageViewWidget::transformChanged,
            this, &ComparePanel::onCmpTransformChanged);
}

void ComparePanel::setImages(ImageDocument* refDoc, ImageDocument* cmpDoc)
{
    m_refView->setImageDocument(refDoc);
    m_cmpView->setImageDocument(cmpDoc);

    // 默认进入同步模式
    m_syncMode = true;
    updateSyncButtonStyle();

    // 自适应视图
    fitToView();
}

void ComparePanel::setSyncMode(bool sync)
{
    m_syncMode = sync;
    updateSyncButtonStyle();

    if (m_syncMode) {
        // 切换到同步模式时，将 cmp 视图对齐到 ref 视图
        m_cmpView->transform().setScale(m_refView->transform().scale());
        m_cmpView->transform().setBasePoint(m_refView->transform().basePoint());
        m_cmpView->update();
    }

    emit syncModeChanged(m_syncMode);
}

bool ComparePanel::isSyncMode() const
{
    return m_syncMode;
}

void ComparePanel::toggleSyncMode()
{
    setSyncMode(!m_syncMode);
}

void ComparePanel::fitToView()
{
    m_refView->fitToView();
    m_cmpView->fitToView();

    // 同步模式下强制两个视图使用相同参数
    if (m_syncMode) {
        m_cmpView->transform().setScale(m_refView->transform().scale());
        m_cmpView->transform().setBasePoint(m_refView->transform().basePoint());
        m_cmpView->update();
    }
}

ImageViewWidget* ComparePanel::refView() const
{
    return m_refView;
}

ImageViewWidget* ComparePanel::cmpView() const
{
    return m_cmpView;
}

// ==================== 同步控制 ====================

void ComparePanel::onRefTransformChanged()
{
    // 防止同步信号循环：如果当前正在同步中，忽略此信号
    if (!m_syncMode || m_syncing) return;

    m_syncing = true;

    // 将 ref 视图的变换参数同步到 cmp 视图
    m_cmpView->transform().setScale(m_refView->transform().scale());
    m_cmpView->transform().setBasePoint(m_refView->transform().basePoint());
    m_cmpView->update();

    m_syncing = false;
}

void ComparePanel::onCmpTransformChanged()
{
    // 防止同步信号循环：如果当前正在同步中，忽略此信号
    if (!m_syncMode || m_syncing) return;

    m_syncing = true;

    // 将 cmp 视图的变换参数同步到 ref 视图
    m_refView->transform().setScale(m_cmpView->transform().scale());
    m_refView->transform().setBasePoint(m_cmpView->transform().basePoint());
    m_refView->update();

    m_syncing = false;
}

// ==================== UI 更新 ====================

void ComparePanel::updateSyncButtonStyle()
{
    if (m_syncMode) {
        m_btSync->setText(QStringLiteral(" 同步模式"));
        m_btSync->setStyleSheet(SYNC_STYLE);
    } else {
        m_btSync->setText(QStringLiteral(" 异步模式"));
        m_btSync->setStyleSheet(ASYNC_STYLE);
    }
}
