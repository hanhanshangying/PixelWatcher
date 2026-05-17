#pragma once

#include <QObject>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QMouseEvent>
#include <QtGlobal>

class QPainter;
class ImageViewWidget;

/**
 * @brief ROI（Region of Interest）截图选区管理器
 *
 * 管理 ROI 选区的创建、调整、移动和绘制。
 * 选区同时维护世界坐标（图像坐标系）和屏幕坐标（Widget坐标系）两个版本，
 * 通过 ImageViewWidget 的 CoordinateTransform 进行同步。
 *
 * 交互模式：
 * - ADJ_SLID:    初始拖拽创建选区（左键按下后默认模式）
 * - ADJ_MOVE:    在选区内部拖拽移动整个选区
 * - ADJ_*TOP/BOTTOM/LEFT/RIGHT: 拖拽8个调整手柄缩放选区
 *
 * 使用方式：
 * 1. setActive(true) 激活截图模式
 * 2. ImageViewWidget 将鼠标事件转发给 handleMouse* 方法
 * 3. paintOverlay() 在 ImageViewWidget::paintEvent 中被调用以绘制叠加层
 * 4. 选区完成后通过 selectionChanged/selectionFinished 信号通知外部
 */
class RoiSelector : public QObject
{
    Q_OBJECT

public:
    /**
     * @brief 选区调整类型枚举
     * 定义左键按住时的调整操作分类
     */
    enum AdjType {
        ADJ_SLID,          ///< 滑动获取初始区域（默认模式）
        ADJ_MOVE,          ///< 整体平移选区
        ADJ_LEFTTOP,       ///< 左上角缩放
        ADJ_LEFTBOTTOM,    ///< 左下角缩放
        ADJ_RIGHTTOP,      ///< 右上角缩放
        ADJ_RIGHTBOTTOM,   ///< 右下角缩放
        ADJ_MIDTOP,        ///< 上中边缘缩放
        ADJ_MIDBOTTOM,     ///< 下中边缘缩放
        ADJ_MIDLEFT,       ///< 左中边缘缩放
        ADJ_MIDRIGHT       ///< 右中边缘缩放
    };

    /**
     * @brief 构造函数
     * @param view 关联的 ImageViewWidget，用于获取坐标变换
     * @param parent 父对象
     */
    explicit RoiSelector(ImageViewWidget* view, QObject* parent = nullptr);

    /**
     * @brief 激活/停用截图模式
     * @param active true 激活，false 停用
     * 停用时会清除所有选区和调整手柄状态。
     */
    void setActive(bool active);

    /** @return 截图模式是否激活 */
    bool isActive() const;

    /**
     * @brief 开始新的选区创建
     * @param screenPos 鼠标按下的屏幕坐标
     * 将左上角设为鼠标位置，重置调整类型为 ADJ_SLID。
     */
    void startSelection(const QPointF& screenPos);

    /**
     * @brief 更新选区（拖拽过程中）
     * @param screenPos 当前鼠标屏幕坐标
     * 根据 m_adjType 执行不同类型的选区调整：
     * - ADJ_SLID: 更新右下角
     * - ADJ_MOVE: 整体平移
     * - ADJ_*: 对应手柄方向的缩放
     */
    void updateSelection(const QPointF& screenPos);

    /**
     * @brief 完成选区（鼠标释放时）
     * 将屏幕坐标同步到世界坐标，规范化矩形（确保 lt < rb），
     * 并发射 selectionFinished 信号。
     */
    void finishSelection();

    /**
     * @brief 重置选区
     * 清除所有选区坐标，恢复初始状态。
     */
    void resetSelection();

    /**
     * @brief 从外部设置选区（如 ImageShot 面板修改后）
     * @param worldRect 图像坐标系中的矩形
     * 同时更新屏幕坐标系中的选区。
     */
    void setSelection(const QRect& worldRect);

    /**
     * @brief 获取图像坐标系下的选区矩形
     * @return 世界坐标矩形，已规范化（左上 < 右下）
     */
    QRect selectionWorldRect() const;

    /**
     * @brief 获取屏幕坐标系下的选区矩形
     * @return 屏幕坐标矩形
     */
    QRectF selectionScreenRect() const;

    /**
     * @brief 绘制 ROI 叠加层
     * @param painter QPainter 对象（调用者需保证在正确的绘制上下文中）
     *
     * 绘制内容：
     * 1. 图像区域的半透明黑色蒙层（未被选中的区域变暗）
     * 2. 选中区域的原始图像（从蒙层中"挖洞"显示原图）
     * 3. 选中区域的虚线蓝色边框
     */
    void paintOverlay(QPainter& painter);

    /**
     * @brief 处理鼠标按下事件
     * @param screenPos 鼠标屏幕坐标
     * @param button 按下的按键
     * @return true 表示事件已被处理（截图模式激活时）
     *
     * 左键：检测调整类型并初始化选区操作
     * 右键：启动拖拽平移（与普通模式的中键平移等效）
     */
    bool handleMousePress(const QPointF& screenPos, Qt::MouseButton button);

    /**
     * @brief 处理鼠标移动事件
     * @param screenPos 鼠标屏幕坐标
     * @return true 表示事件已被处理
     *
     * 按下状态：更新选区
     * 悬浮状态：更新光标形状
     */
    bool handleMouseMove(const QPointF& screenPos);

    /**
     * @brief 处理鼠标释放事件
     * @param screenPos 鼠标屏幕坐标
     * @param button 释放的按键
     * @return true 表示事件已被处理
     */
    bool handleMouseRelease(const QPointF& screenPos, Qt::MouseButton button);

    /**
     * @brief 根据鼠标位置获取合适的光标形状
     * @param screenPos 鼠标屏幕坐标
     * @return 推荐的光标形状
     * - 选区内部: SizeAllCursor（十字箭头，表示可移动）
     * - 角点手柄: SizeFDiagCursor / SizeBDiagCursor
     * - 边缘手柄: SizeVerCursor / SizeHorCursor
     * - 其他位置: ArrowCursor
     */
    Qt::CursorShape cursorShape(const QPointF& screenPos) const;

signals:
    /**
     * @brief 选区发生变化（拖拽过程中持续发射）
     * @param worldRect 当前选区的世界坐标矩形
     */
    void selectionChanged(const QRect& worldRect);

    /**
     * @brief 选区完成（鼠标释放时发射一次）
     * @param worldRect 最终选区的世界坐标矩形
     */
    void selectionFinished(const QRect& worldRect);

private:
    /**
     * @brief 更新8个调整手柄的矩形区域
     * 根据当前屏幕坐标选区计算各手柄的位置和大小。
     * 手柄大小为选区宽高的 10% × 2。
     */
    void updateControlRects();

    /**
     * @brief 检测鼠标位置对应的调整类型
     * @param screenPos 鼠标屏幕坐标
     * @return 对应的 AdjType
     * 检测顺序：角点 → 边缘 → 选区内部 → 默认(ADJ_SLID)
     */
    AdjType detectAdjType(const QPointF& screenPos) const;

    /**
     * @brief 根据调整类型改变选区区域
     * @param mousePos 当前鼠标屏幕坐标
     * 根据 m_adjType 的值，修改 m_ltScreen/m_rbScreen 的坐标。
     */
    void adjustSelectionRect(const QPointF& mousePos);

    /**
     * @brief 将屏幕坐标选区同步到世界坐标
     * 使用 ImageViewWidget 的 CoordinateTransform 进行反向映射。
     */
    void syncScreenToWorld();

    /**
     * @brief 将世界坐标选区同步到屏幕坐标
     * 使用 ImageViewWidget 的 CoordinateTransform 进行正向映射。
     */
    void syncWorldToScreen();

private:
    ImageViewWidget* m_view;       ///< 关联的图像显示控件
    bool m_active = false;         ///< 截图模式是否激活

    // ---- 选区状态 ----
    QPointF m_ltWorld;             ///< 选区左上角（图像坐标系）
    QPointF m_rbWorld;             ///< 选区右下角（图像坐标系）
    QPointF m_ltScreen;            ///< 选区左上角（屏幕坐标系）
    QPointF m_rbScreen;            ///< 选区右下角（屏幕坐标系）

    AdjType m_adjType = ADJ_SLID;  ///< 当前调整类型
    QPointF m_lastMousePos;        ///< 上一次鼠标位置（用于计算移动增量）

    // ---- 8个调整手柄区域（屏幕坐标系）----
    QRectF m_ltCtrl;   ///< 左上角手柄
    QRectF m_mtCtrl;   ///< 上中手柄
    QRectF m_rtCtrl;   ///< 右上角手柄
    QRectF m_lmCtrl;   ///< 左中手柄
    QRectF m_rmCtrl;   ///< 右中手柄
    QRectF m_lbCtrl;   ///< 左下角手柄
    QRectF m_mbCtrl;   ///< 下中手柄
    QRectF m_rbCtrl;   ///< 右下角手柄

    /// 手柄大小占选区尺寸的比例
    static constexpr qreal HANDLE_RATIO = 0.1;

    bool m_leftPressed = false;    ///< 左键是否按下
    bool m_rightPressed = false;   ///< 右键是否按下
};
