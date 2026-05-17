#pragma once

#include <QTransform>
#include <QPointF>
#include <QRect>
#include <QRectF>
#include <QVector>
#include <QLineF>
#include <QtGlobal>

/**
 * @brief 坐标变换模块
 *
 * 封装图像坐标系与屏幕（Widget）坐标系之间的双向变换，
 * 提供缩放（以鼠标位置为焦点）和平移操作。
 *
 * 坐标系说明：
 * - 世界坐标（World）：图像像素坐标系，原点在图像左上角，单位为像素
 * - 屏幕坐标（Screen）：Widget 控件坐标系，原点在控件左上角，单位为像素
 *
 * 变换原理：
 *   screenPt = basePoint + worldPt * scale
 *   即先对世界坐标进行缩放，再平移到屏幕上的起始位置。
 *   QTransform 内部等价于：translate(basePoint) → scale(scale)
 *
 * 该类消除了原代码中普通视图和对比视图的重复实现，
 * 通过统一的接口服务所有需要坐标变换的场景。
 */
class CoordinateTransform
{
public:
    /**
     * @brief 构造函数，初始化为默认状态
     * 默认 basePoint=(0,0)，scale=1.0
     */
    CoordinateTransform();

    /**
     * @brief 获取当前变换矩阵
     * @return QTransform 变换矩阵，可用于 QPainter::setWorldTransform
     *
     * 变换顺序：先 translate(basePoint)，再 scale(scale)。
     * 这意味着图像的 (0,0) 点会映射到屏幕的 basePoint 位置。
     */
    QTransform getTransform() const;

    /**
     * @brief 世界坐标 → 屏幕坐标
     * @param worldPt 世界坐标系中的点
     * @return 屏幕坐标系中的对应点
     */
    QPointF worldToScreen(const QPointF& worldPt) const;

    /**
     * @brief 屏幕坐标 → 世界坐标
     * @param screenPt 屏幕坐标系中的点
     * @return 世界坐标系中的对应点
     */
    QPointF screenToWorld(const QPointF& screenPt) const;

    /**
     * @brief 以鼠标位置为焦点进行缩放
     * @param mouseScreenPt 鼠标在屏幕坐标系中的位置（缩放焦点）
     * @param zoomIn true 为放大，false 为缩小
     *
     * 缩放原理：
     * 1. 获取图像原点 (0,0) 在屏幕上的当前位置 p
     * 2. 计算鼠标位置与图像原点的偏移 (mousePt - p)
     * 3. 放大时：缩小偏移（除以 ZOOM_FACTOR），图像看起来靠近鼠标
     *    缩小时：放大偏移（乘以 ZOOM_FACTOR），图像看起来远离鼠标
     * 4. 新的 basePoint = mousePt + 调整后的偏移
     *
     * 这样保证鼠标所指的图像位置在缩放前后保持不变。
     */
    void zoom(const QPointF& mouseScreenPt, bool zoomIn);

    /**
     * @brief 平移图像
     * @param delta 屏幕坐标系中的移动增量
     * 直接将 delta 累加到 basePoint 上，实现图像跟随鼠标拖动。
     */
    void pan(const QPointF& delta);

    /**
     * @brief 计算图像自适应居中的变换参数
     * @param viewWidth  视图宽度
     * @param viewHeight 视图高度
     * @param imgWidth   图像宽度
     * @param imgHeight  图像高度
     * @param ratio      图像占视图的比例（默认 0.8，即 80%）
     * @return 实际的缩放比例
     *
     * 计算逻辑：
     * 1. 分别计算水平/垂直方向的缩放比，取较小值保证图像完全可见
     * 2. 计算图像居中时左上角在视图中的坐标
     * 3. 更新 m_basePoint 和 m_scale
     */
    qreal fitToView(int viewWidth, int viewHeight,
                    int imgWidth, int imgHeight, qreal ratio = 0.8);

    /**
     * @brief 获取当前缩放比例
     * @return 缩放比例，1.0 表示原始大小
     */
    qreal scale() const;

    /**
     * @brief 设置缩放比例
     * @param scale 新的缩放比例，会被限制在 [MIN_SCALE, MAX_SCALE] 范围内
     */
    void setScale(qreal scale);

    /**
     * @brief 获取当前基准点（图像左上角在屏幕上的位置）
     * @return 屏幕坐标系中的基准点
     */
    QPointF basePoint() const;

    /**
     * @brief 设置基准点
     * @param pt 新的基准点（屏幕坐标系）
     */
    void setBasePoint(const QPointF& pt);

    /**
     * @brief 获取视场内可见的世界坐标矩形
     * @param widgetRect 控件的矩形区域（屏幕坐标系）
     * @return 世界坐标系中的矩形，用于确定需要绘制的像素范围
     */
    QRect visibleWorldRect(const QRect& widgetRect) const;

    /**
     * @brief 生成像素网格边界线
     * @param worldRect 世界坐标系中需要绘制网格的矩形区域
     * @return 网格线集合（屏幕坐标系），可直接传递给 QPainter::drawLines
     *
     * 为 worldRect 内的每一行和每一列生成一条水平线和垂直线，
     * 用于高缩放倍数下的像素边界可视化。
     */
    QVector<QLineF> pixelBoundaryLines(const QRect& worldRect) const;

    /**
     * @brief 重置为默认状态
     * basePoint=(0,0), scale=1.0
     */
    void reset();

    /// 缩放步长因子：每滚动一次，缩放变化 1/√2 ≈ 0.707
    static constexpr qreal ZOOM_FACTOR = 0.707;

    /// 最小缩放比例（防止过度缩小导致数值问题）
    static constexpr qreal MIN_SCALE = 0.01;

    /// 最大缩放比例（防止过度放大导致渲染性能问题）
    static constexpr qreal MAX_SCALE = 1000.0;

private:
    QPointF m_basePoint;  ///< 图像 (0,0) 在屏幕坐标系中的位置
    qreal m_scale;        ///< 当前缩放比例
};
