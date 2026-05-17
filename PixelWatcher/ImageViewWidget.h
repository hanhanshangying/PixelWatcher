#pragma once

#include <QWidget>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QWheelEvent>

#include "ImageDocument.h"
#include "CoordinateTransform.h"

class QPainter;
class RoiSelector;

/**
 * @brief 图像显示控件
 *
 * 自定义 QWidget 子类，负责图像的渲染显示和鼠标/滚轮交互。
 * 替代了原代码中通过 eventFilter 拦截 QWidget 事件的反模式，
 * 采用标准的 Qt 子类化方式重写 paintEvent 等事件处理函数。
 *
 * 主要功能：
 * - 图像渲染（含坐标变换）
 * - 缩放平移交互（鼠标拖拽平移，滚轮缩放）
 * - 高倍缩放下的像素网格绘制（scale > 30）
 * - 超高倍缩放下的像素值文字叠加（scale > 64）
 * - 鼠标位置和像素值信息输出（供状态栏使用）
 *
 * 该控件不持有 ImageDocument 的所有权，由外部管理图片数据生命周期。
 */
class ImageViewWidget : public QWidget
{
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父控件
     */
    explicit ImageViewWidget(QWidget* parent = nullptr);

    /**
     * @brief 设置图片数据文档
     * @param doc ImageDocument 指针（不获取所有权）
     * 设置后控件将渲染该文档中的图片，并自动适配视图。
     */
    void setImageDocument(ImageDocument* doc);

    /**
     * @brief 获取当前图片文档
     * @return ImageDocument 指针，可能为 nullptr
     */
    ImageDocument* imageDocument() const;

    /**
     * @brief 获取坐标变换对象的引用（可修改）
     * @return CoordinateTransform 引用，可直接操作缩放/平移
     * 用于 RoiSelector 等外部模块需要进行坐标变换的场景。
     */
    CoordinateTransform& transform();

    /**
     * @brief 获取坐标变换对象的常量引用
     * @return CoordinateTransform 常量引用
     */
    const CoordinateTransform& transform() const;

    /**
     * @brief 图像自适应居中
     * 根据当前控件大小和图片尺寸，计算最佳缩放和位置，
     * 使图像居中显示且占视图的 80%。
     */
    void fitToView();

    /**
     * @brief 设置 ROI 选区管理器
     * @param selector RoiSelector 指针（不获取所有权）
     * 设置后 paintEvent 会自动调用 selector->paintOverlay() 绘制选区叠加层。
     */
    void setRoiSelector(RoiSelector* selector);

    /**
     * @brief 获取 ROI 选区管理器
     * @return RoiSelector 指针，可能为 nullptr
     */
    RoiSelector* roiSelector() const;

    /**
     * @brief 设置背景色
     * @param color 背景颜色（默认为浅灰色 QColor(240,240,240)）
     */
    void setBgColor(const QColor& color);

    /**
     * @brief 获取当前背景色
     * @return 背景颜色
     */
    QColor bgColor() const;

signals:
    /**
     * @brief 鼠标在世界坐标中的位置变化
     * @param posInfo 格式化字符串，包含坐标和像素值信息
     * 连接到主窗口状态栏的更新。
     */
    void mouseWorldPosChanged(const QString& posInfo);

    /**
     * @brief 缩放比例变化
     * @param scale 新的缩放比例
     */
    void scaleChanged(qreal scale);

    /**
     * @brief 鼠标左键按下
     * @param screenPos 屏幕坐标
     * @param worldPos 世界坐标
     */
    void leftMousePressed(const QPointF& screenPos, const QPointF& worldPos);

    /**
     * @brief 鼠标左键释放
     * @param screenPos 屏幕坐标
     * @param worldPos 世界坐标
     */
    void leftMouseReleased(const QPointF& screenPos, const QPointF& worldPos);

    /**
     * @brief 鼠标拖拽移动（左键/中键/右键按下状态）
     * @param screenPos 当前屏幕坐标
     * @param worldPos 当前世界坐标
     */
    void mouseDragged(const QPointF& screenPos, const QPointF& worldPos);

    /**
     * @brief 鼠标悬浮移动（无按键按下状态）
     * @param screenPos 当前屏幕坐标
     * @param worldPos 当前世界坐标
     */
    void mouseHovered(const QPointF& screenPos, const QPointF& worldPos);

    /**
     * @brief 坐标变换发生变化（缩放或平移）
     * 在任何导致 basePoint 或 scale 改变的操作后发射，
     * 包括鼠标拖拽、滚轮缩放、窗口 resize、ROI 右键平移等。
     * 用于 ComparePanel 等外部模块监听变换同步。
     */
    void transformChanged();

protected:
    /**
     * @brief 绘制事件
     * 按顺序调用：paintImage → paintPixelGrid → paintPixelValues
     * 子类可重写以添加自定义叠加层（如 ROI 选区）。
     */
    void paintEvent(QPaintEvent* event) override;

    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    /**
     * @brief 绘制图像主体
     * @param painter QPainter 对象
     * 设置世界变换矩阵，将图像绘制到控件上。
     */
    void paintImage(QPainter& painter);

    /**
     * @brief 绘制像素网格
     * @param painter QPainter 对象
     * 当缩放比例 > 30 时，在可见区域内绘制灰色像素边界网格线，
     * 帮助用户在超高倍缩放下区分单个像素。
     */
    void paintPixelGrid(QPainter& painter);

    /**
     * @brief 绘制像素值文字叠加
     * @param painter QPainter 对象
     * 当缩放比例 > 64 时，在每个像素上方绘制其灰度值或 RGB 值，
     * 文字带有灰色背景以提高可读性。
     */
    void paintPixelValues(QPainter& painter);

private:
    ImageDocument* m_doc = nullptr;        ///< 图片数据文档（不拥有所有权）
    CoordinateTransform m_transform;       ///< 坐标变换器
    RoiSelector* m_roiSelector = nullptr;  ///< ROI 选区管理器（不拥有所有权）
    QColor m_bgColor{240, 240, 240};       ///< 背景颜色

    bool m_leftPressed = false;            ///< 左键是否按下
    bool m_middlePressed = false;          ///< 中键是否按下
    bool m_rightPressed = false;           ///< 右键是否按下
    QPointF m_lastMousePos;                ///< 上一次鼠标位置（屏幕坐标，用于计算拖拽增量）
    QSize m_oldSize;                       ///< 上一次控件尺寸（用于 resizeEvent 中计算居中偏移）

    static constexpr qreal PIXEL_GRID_THRESHOLD = 30.0;   ///< 像素网格显示的缩放阈值
    static constexpr qreal PIXEL_VALUE_THRESHOLD = 64.0;  ///< 像素值文字显示的缩放阈值
};
