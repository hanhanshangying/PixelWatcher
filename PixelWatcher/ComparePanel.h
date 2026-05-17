#pragma once

#include <QWidget>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>

#include "ImageViewWidget.h"
#include "ImageDocument.h"

/**
 * @brief 图片对比面板
 *
 * 提供左右两个 ImageViewWidget 并排显示两张图片，
 * 支持同步/异步缩放平移模式。
 *
 * 同步模式：两个视图共享缩放比例和基准点，
 *           操作任一视图时另一视图自动跟随。
 * 异步模式：两个视图完全独立操作。
 *
 * 面板布局：
 * ┌────────────┬──────┬────────────┐
 * │  参考图像   │ 按钮 │  对比图像   │
 * │ (refView)  │ 栏   │ (cmpView)  │
 * └────────────┴──────┴────────────┘
 *
 * 按钮栏包含：打开图片1、打开图片2、同步/异步切换、返回
 */
class ComparePanel : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父控件
     */
    explicit ComparePanel(QWidget* parent = nullptr);

    /**
     * @brief 设置对比图片
     * @param refDoc 参考图像文档（左侧）
     * @param cmpDoc 对比图像文档（右侧）
     * 设置后会自动适配视图并进入同步模式。
     */
    void setImages(ImageDocument* refDoc, ImageDocument* cmpDoc);

    /**
     * @brief 设置同步模式
     * @param sync true 为同步模式，false 为异步模式
     * 切换到同步模式时，会将 cmp 视图对齐到 ref 视图。
     */
    void setSyncMode(bool sync);

    /** @return 当前是否为同步模式 */
    bool isSyncMode() const;

    /**
     * @brief 切换同步/异步模式
     * 同步→异步 或 异步→同步
     */
    void toggleSyncMode();

    /**
     * @brief 图像自适应居中
     * 将两个视图都适配到各自控件大小。
     */
    void fitToView();

    /**
     * @brief 获取参考图像视图控件
     * @return ImageViewWidget 指针
     */
    ImageViewWidget* refView() const;

    /**
     * @brief 获取对比图像视图控件
     * @return ImageViewWidget 指针
     */
    ImageViewWidget* cmpView() const;

signals:
    /** @brief 用户点击返回按钮 */
    void backRequested();

    /** @brief 用户点击打开参考图按钮 */
    void openRefRequested();

    /** @brief 用户点击打开对比图按钮 */
    void openCmpRequested();

    /** @brief 同步模式变化信号，参数为当前是否同步 */
    void syncModeChanged(bool sync);

private:
    /**
     * @brief 初始化 UI 布局
     * 创建两个 ImageViewWidget 和中间按钮栏，
     * 使用 QGridLayout 实现左右对称布局。
     */
    void setupUi();

    /**
     * @brief 参考视图缩放/平移变化时的处理
     * 同步模式下将 ref 的变换同步到 cmp 视图。
     * 使用 m_syncing 标志防止信号循环。
     */
    void onRefTransformChanged();

    /**
     * @brief 对比视图缩放/平移变化时的处理
     * 同步模式下将 cmp 的变换同步到 ref 视图。
     * 使用 m_syncing 标志防止信号循环。
     */
    void onCmpTransformChanged();

    /**
     * @brief 更新同步模式按钮的文本和样式
     * 同步模式：粉色背景 + "同步模式"
     * 异步模式：深蓝背景 + "异步模式"
     */
    void updateSyncButtonStyle();

private:
    ImageViewWidget* m_refView;     ///< 参考图像视图
    ImageViewWidget* m_cmpView;     ///< 对比图像视图

    QPushButton* m_btOpen1;        ///< 打开参考图按钮
    QPushButton* m_btOpen2;        ///< 打开对比图按钮
    QPushButton* m_btSync;         ///< 同步/异步切换按钮
    QPushButton* m_btBack;         ///< 返回按钮

    bool m_syncMode  = true;       ///< 当前是否为同步模式
    bool m_syncing   = false;      ///< 防止同步信号循环的标志

    // 同步模式按钮样式表
    static const QString SYNC_STYLE;     ///< 同步模式按钮样式
    static const QString ASYNC_STYLE;    ///< 异步模式按钮样式
};
