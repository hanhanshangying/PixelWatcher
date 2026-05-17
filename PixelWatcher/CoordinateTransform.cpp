#include "CoordinateTransform.h"
#include <algorithm>

CoordinateTransform::CoordinateTransform()
    : m_basePoint(0, 0)
    , m_scale(1.0)
{
}

QTransform CoordinateTransform::getTransform() const
{
    QTransform transform;
    // 先平移到基准点，再进行缩放
    // 这样图像的 (0,0) 会映射到屏幕的 m_basePoint 位置
    transform.translate(m_basePoint.x(), m_basePoint.y());
    transform.scale(m_scale, m_scale);
    return transform;
}

QPointF CoordinateTransform::worldToScreen(const QPointF& worldPt) const
{
    // 利用 QTransform 的 map 函数进行坐标映射
    QTransform t = getTransform();
    return t.map(worldPt);
}

QPointF CoordinateTransform::screenToWorld(const QPointF& screenPt) const
{
    // 获取变换矩阵的逆矩阵，将屏幕坐标映射回世界坐标
    QTransform t = getTransform();
    QTransform inv = t.inverted();
    return inv.map(screenPt);
}

void CoordinateTransform::zoom(const QPointF& mouseScreenPt, bool zoomIn)
{
    // 计算期望的新缩放比例
    qreal newScale = zoomIn ? (m_scale / ZOOM_FACTOR) : (m_scale * ZOOM_FACTOR);

    // 限制缩放范围
    newScale = qBound(MIN_SCALE, newScale, MAX_SCALE);

    // 若缩放比例未实际变化（已达极限），直接返回，不改变图像位置
    if (qFuzzyCompare(newScale, m_scale))
        return;

    // 根据实际缩放比例计算新的基准点，保证鼠标所指的图像位置在缩放前后保持不变
    // 推导：mouseScreenPt = basePoint + worldPt * scale
    //       worldPt = (mouseScreenPt - basePoint) / scale
    //       newBasePoint = mouseScreenPt - worldPt * newScale
    //                   = mouseScreenPt - (mouseScreenPt - basePoint) * newScale / scale
    QPointF newBasePoint = mouseScreenPt - (mouseScreenPt - m_basePoint) * (newScale / m_scale);

    m_scale = newScale;
    m_basePoint = newBasePoint;
}

void CoordinateTransform::pan(const QPointF& delta)
{
    // 直接将移动增量叠加到基准点上
    m_basePoint += delta;
}

qreal CoordinateTransform::fitToView(int viewWidth, int viewHeight,
                                      int imgWidth, int imgHeight, qreal ratio)
{
    // 边界检查：防止零尺寸导致除零或 scale 为 0
    if (imgWidth <= 0 || imgHeight <= 0 || viewWidth <= 0 || viewHeight <= 0)
        return m_scale;

    // 分别计算水平和垂直方向的缩放比例
    qreal sw = ratio * viewWidth / (1.0 * imgWidth);
    qreal sh = ratio * viewHeight / (1.0 * imgHeight);

    // 取较小值，确保图像在两个方向上都完全可见
    qreal s = std::min(sw, sh);

    // 限制缩放范围，与 setScale() 保持一致
    s = qBound(MIN_SCALE, s, MAX_SCALE);

    // 计算图像居中时左上角在视图中的坐标
    int x = viewWidth / 2 - static_cast<int>(imgWidth * s) / 2;
    int y = viewHeight / 2 - static_cast<int>(imgHeight * s) / 2;

    m_basePoint = QPoint(x, y);
    m_scale = s;

    return s;
}

qreal CoordinateTransform::scale() const
{
    return m_scale;
}

void CoordinateTransform::setScale(qreal scale)
{
    // 限制缩放范围，防止数值溢出或渲染性能问题
    m_scale = qBound(MIN_SCALE, scale, MAX_SCALE);
}

QPointF CoordinateTransform::basePoint() const
{
    return m_basePoint;
}

void CoordinateTransform::setBasePoint(const QPointF& pt)
{
    m_basePoint = pt;
}

QRect CoordinateTransform::visibleWorldRect(const QRect& widgetRect) const
{
    // 将控件矩形的左上角和右下角转换为世界坐标
    // 注意：QRect 的 right/bottom = x+width-1 / y+height-1，
    // 此处需用 x()+width() / y()+height() 获取边界外侧点
    QPointF tl = screenToWorld(QPointF(widgetRect.x(), widgetRect.y()));
    QPointF br = screenToWorld(QPointF(widgetRect.x() + widgetRect.width(),
                                        widgetRect.y() + widgetRect.height()));
    return QRect(tl.toPoint(), br.toPoint());
}

QVector<QLineF> CoordinateTransform::pixelBoundaryLines(const QRect& worldRect) const
{
    QVector<QLineF> lines;

    // 为每一行像素生成一条水平边界线
    for (int y = worldRect.y(); y < worldRect.y() + worldRect.height(); ++y) {
        QPointF left  = worldToScreen(QPointF(worldRect.x() - 1, y));
        QPointF right = worldToScreen(QPointF(worldRect.x() + worldRect.width() + 1, y));
        lines.append(QLineF(left, right));
    }

    // 为每一列像素生成一条垂直边界线
    for (int x = worldRect.x(); x < worldRect.x() + worldRect.width(); ++x) {
        QPointF top    = worldToScreen(QPointF(x, worldRect.y() - 1));
        QPointF bottom = worldToScreen(QPointF(x, worldRect.y() + worldRect.height() + 1));
        lines.append(QLineF(top, bottom));
    }

    return lines;
}

void CoordinateTransform::reset()
{
    m_basePoint = QPointF(0, 0);
    m_scale = 1.0;
}
