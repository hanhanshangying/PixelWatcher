#pragma once

#include <QtWidgets/QMainWindow>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QShowEvent>
#include <QKeyEvent>
#include <QStringList>
#include <QPushButton>
#include <QTimer>

#include "ui_PixelWatcher.h"
#include "ImageDocument.h"
#include "ImageViewWidget.h"
#include "RoiSelector.h"
#include "ComparePanel.h"
#include "ImageShot.h"
#include "About.h"

/**
 * @brief PixelWatcher 主窗口
 *
 * 负责协调各功能模块，主要职责：
 * - 模式切换（普通看图 / 截图 / 对比）
 * - 菜单栏 / 工具栏 / 状态栏的创建与管理
 * - 模块之间的信号与槽
 *
 * 具体图像渲染、坐标变换、ROI 截图、对比图逻辑
 * 已分别委派给 ImageViewWidget、CoordinateTransform、
 * RoiSelector、ComparePanel 等独立模块。
 */
class PixelWatcher : public QMainWindow
{
    Q_OBJECT

public:
    PixelWatcher(QWidget* parent = nullptr);

    ~PixelWatcher();

    /**
     * @brief 打开指定文件
     * @param filename 图片文件路径，如果为空则使用默认图片
     * 供 main() 传入命令行参数，实现文件关联打开。
     */
    void openFile(const QString& filename);

protected:
    void showEvent(QShowEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void InitViewer();
    void InitStatusBar();

    /**
     * @brief 扫描当前图像所在文件夹的所有图像文件
     * 填充 m_folderImages 列表并设置 m_currentIndex。
     */
    void scanFolderImages();

    /**
     * @brief 更新导航按钮和统计标签的位置
     * 在 resizeEvent 中调用。
     */
    void updateOverlayPositions();

    /**
     * @brief 更新灰度统计信息标签内容
     */
    void updateStatsOverlay();

    // ---- 模式切换 ----

    void enterNormalMode();
    void enterScreenshotMode();
    void enterCompareMode();

    // ---- 状态栏更新 ----

    void updatePosInfo(const QString& info);
    void updateScaleInfo(qreal scale);
    void updateSizeInfo();

private slots:
    void OpenPic();
    void endShotting();
    void savePicture();
    void resetShot();
    void modifyShot(QRect rect);
    void OnBtOpen1Clicked();
    void OnBtOpen2Clicked();

private:
    Ui::PixelWatcherClass ui;

    // ---- 核心数据 ----
    ImageDocument*   m_doc;          ///< 当前图片数据文档
    ImageViewWidget* m_viewWidget;   ///< 看图视图控件
    RoiSelector*     m_roiSelector;  ///< ROI 截图选区管理器
    ComparePanel*    m_comparePanel; ///< 对比面板
    ImageShot*       m_shotPanel;    ///< 截图操作面板（浮动对话框）

    // ---- 对比模式专用图片文档 ----
    ImageDocument*   m_refDoc;       ///< 参考图文档
    ImageDocument*   m_cmpDoc;       ///< 对比图文档

    // ---- 状态栏标签 ----
    QLabel* m_sizeLabel;             ///< 图片尺寸标签
    QLabel* m_posLabel;              ///< 鼠标位置/像素值标签
    QLabel* m_scaleLabel;            ///< 缩放倍率标签
    QLabel* m_versionLabel;          ///< 版本号标签

    // ---- 单图模式浮层控件 ----
    QPushButton* m_prevBtn;          ///< 上一张导航按钮
    QPushButton* m_nextBtn;          ///< 下一张导航按钮
    QLabel*      m_statsLabel;       ///< 灰度统计信息标签

    // ---- 状态 ----
    QString m_filename;              ///< 当前图片文件路径
    QStringList m_folderImages;      ///< 当前文件夹中的图像文件列表
    int m_currentIndex = -1;         ///< 当前图像在 m_folderImages 中的索引

    static const QString APP_VERSION;  ///< 应用版本号
};
