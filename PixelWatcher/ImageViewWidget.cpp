#include "ImageViewWidget.h"
#include "RoiSelector.h"
#include <QPainter>
#include <QResizeEvent>

ImageViewWidget::ImageViewWidget(QWidget* parent)
    : QWidget(parent)
{
    // 启用鼠标追踪，即使不按下按键也能接收 mouseMoveEvent
    setMouseTracking(true);
}

void ImageViewWidget::setImageDocument(ImageDocument* doc)
{
    m_doc = doc;
}

ImageDocument* ImageViewWidget::imageDocument() const
{
    return m_doc;
}

CoordinateTransform& ImageViewWidget::transform()
{
    return m_transform;
}

const CoordinateTransform& ImageViewWidget::transform() const
{
    return m_transform;
}

void ImageViewWidget::fitToView()
{
    if (!m_doc || m_doc->isNull()) return;

    m_transform.fitToView(width(), height(), m_doc->width(), m_doc->height());
    update();
}

void ImageViewWidget::setBgColor(const QColor& color)
{
    m_bgColor = color;
}

QColor ImageViewWidget::bgColor() const
{
    return m_bgColor;
}

void ImageViewWidget::setRoiSelector(RoiSelector* selector)
{
    m_roiSelector = selector;
}

RoiSelector* ImageViewWidget::roiSelector() const
{
    return m_roiSelector;
}

// ==================== 绘制事件 ====================

void ImageViewWidget::paintEvent(QPaintEvent* /*event*/)
{
    if (!m_doc || m_doc->isNull()) return;

    QPainter painter(this);

    // 1. 填充背景色
    painter.fillRect(rect(), m_bgColor);

    // 2. 绘制图像主体
    paintImage(painter);

    // 3. 高倍缩放时绘制像素网格
    if (m_transform.scale() > PIXEL_GRID_THRESHOLD) {
        paintPixelGrid(painter);
    }

    // 4. 超高倍缩放时绘制像素值文字
    if (m_transform.scale() > PIXEL_VALUE_THRESHOLD) {
        paintPixelValues(painter);
    }

    // 5. ROI 截图叠加层（如果 RoiSelector 已激活）
    if (m_roiSelector && m_roiSelector->isActive()) {
        m_roiSelector->paintOverlay(painter);
    }
}

void ImageViewWidget::paintImage(QPainter& painter)
{
    painter.save();

    // 设置世界变换矩阵，将图像坐标映射到屏幕坐标
    QTransform transform = m_transform.getTransform();
    painter.setWorldTransform(transform);

    // 在世界坐标原点绘制图像
    painter.drawImage(QPoint(0, 0), m_doc->image());

    painter.restore();
}

void ImageViewWidget::paintPixelGrid(QPainter& painter)
{
    // 计算当前视场内的世界坐标范围
    // paintEvent 中使用控件自身坐标系，原点始终为 (0,0)
    QRect viewRect(0, 0, width(), height());
    QRect worldRect = m_transform.visibleWorldRect(viewRect);

    // 裁剪到图像范围内
    worldRect = worldRect.intersected(QRect(0, 0, m_doc->width(), m_doc->height()));
    if (worldRect.isEmpty()) return;

    // 生成像素网格边界线并绘制
    QPen pen(Qt::gray);
    painter.setPen(pen);
    QVector<QLineF> lines = m_transform.pixelBoundaryLines(worldRect);
    painter.drawLines(lines);
}

void ImageViewWidget::paintPixelValues(QPainter& painter)
{
    // 计算当前视场内的世界坐标范围
    // paintEvent 中使用控件自身坐标系，原点始终为 (0,0)
    QRect viewRect(0, 0, width(), height());
    QRect worldRect = m_transform.visibleWorldRect(viewRect);

    // 裁剪到图像范围内
    worldRect = worldRect.intersected(QRect(0, 0, m_doc->width(), m_doc->height()));
    if (worldRect.isEmpty()) return;

    // ---- 优化1：预计算字体指标，避免每像素重复查询 ----
    QFont font;
    font.setFamily("Times");
    font.setPointSize(8);
    painter.setFont(font);
    QFontMetrics fm = painter.fontMetrics();
    const int charHeight = fm.height();

    // ---- 优化2：0-255 数值字符串查表，避免每像素 QString::number() ----
    static QVector<QString> s_numLut;
    if (s_numLut.isEmpty()) {
        s_numLut.reserve(256);
        for (int v = 0; v < 256; ++v)
            s_numLut.push_back(QString::number(v));
    }

    // ---- 优化3：预计算坐标变换增量，避免每像素调用 worldToScreen() ----
    // 相邻像素的屏幕坐标差恒定 = scale
    const qreal scale = m_transform.scale();
    // 第一个像素中心的世界坐标
    const qreal x0 = worldRect.x() + 0.5;
    const qreal y0 = worldRect.y() + 0.5;
    // 第一个像素中心的屏幕坐标
    const QPointF firstScreen = m_transform.worldToScreen(QPointF(x0, y0));
    // 每向右/下移动一个像素，屏幕坐标增加 scale
    const qreal dx = scale;
    const qreal dy = scale;

    const bool isGray = (m_doc->channelCount() == 1);
    const int textLineCount = isGray ? 1 : 3;

    // ---- 优化4：分两遍绘制，先批量背景再批量文字，减少画笔切换 ----
    // 收集所有背景矩形和文字矩形信息
    // 灰度图：每个像素1个背景+1个文字；RGB图：每个像素1个背景+3个文字
    const int pixelCount = worldRect.width() * worldRect.height();

    // 预分配空间
    QVector<QRectF> bgRects;
    QVector<QRectF> textRects;     // 用于 drawText(Qt::AlignCenter) 居中绘制
    QVector<int> textIndices;      // 指向 s_numLut 的索引
    bgRects.reserve(pixelCount);
    textRects.reserve(isGray ? pixelCount : pixelCount * 3);
    textIndices.reserve(isGray ? pixelCount : pixelCount * 3);

    // ---- 优化5：使用 scanLine() 直接内存访问替代 QImage::pixel() ----
    const QImage& img = m_doc->image();
    const int bpl = m_doc->bytesPerLine();
    const QImage::Format fmt = img.format();
    const bool isIndexed8  = (fmt == QImage::Format_Indexed8);
    const bool isGrayscale8 = (fmt == QImage::Format_Grayscale8);
    const bool isMono       = (fmt == QImage::Format_Mono);
    const QVector<QRgb> colorTable = isIndexed8 ? img.colorTable() : QVector<QRgb>();

    // 遍历可见像素，计算背景矩形和文字矩形
    qreal screenY = firstScreen.y();
    for (int wy = worldRect.y(); wy < worldRect.y() + worldRect.height(); ++wy) {
        const uchar* line = m_doc->scanLine(wy);
        qreal screenX = firstScreen.x() + (worldRect.x() - worldRect.x()) * dx;  // 每行重新对齐

        for (int wx = worldRect.x(); wx < worldRect.x() + worldRect.width(); ++wx) {
            // 从 scanLine 直接读取像素值，避免 pixel() 的边界检查和格式转换
            int grayOrR = 0, g = 0, b = 0;
            if (isGrayscale8) {
                grayOrR = line[wx];
            } else if (isIndexed8) {
                grayOrR = qGray(colorTable[line[wx]]);
            } else if (isMono) {
                grayOrR = (line[wx / 8] & (0x80 >> (wx % 8))) ? 0 : 255;
            } else {
                // RGB32 / ARGB32 等格式：每像素4字节 BGRA
                const QRgb* px = reinterpret_cast<const QRgb*>(line) + wx;
                grayOrR = qRed(*px);
                g = qGreen(*px);
                b = qBlue(*px);
            }

            if (isGray) {
                // 灰度图像：单行文字，背景居中于像素
                const QString& numStr = s_numLut[grayOrR];
                int strWidth = fm.horizontalAdvance(numStr);
                QRectF bgRect(screenX - (strWidth + 2) / 2.0,
                              screenY - (charHeight + 2) / 2.0,
                              strWidth + 2,
                              charHeight + 2);
                bgRects.push_back(bgRect);
                textRects.push_back(bgRect);
                textIndices.push_back(grayOrR);
            } else {
                // RGB图像：三行文字，背景居中于像素
                const QString& rStr = s_numLut[grayOrR];
                const QString& gStr = s_numLut[g];
                const QString& bStr = s_numLut[b];
                // 取三通道中最大字符串宽度，确保背景能覆盖所有数字
                int strWidth = fm.horizontalAdvance(rStr);
                int gWidth = fm.horizontalAdvance(gStr);
                int bWidth = fm.horizontalAdvance(bStr);
                if (gWidth > strWidth) strWidth = gWidth;
                if (bWidth > strWidth) strWidth = bWidth;
                double bgHeight = charHeight * 3.0 + 2.0;
                QRectF bgRect(screenX - (strWidth + 2) / 2.0,
                              screenY - bgHeight / 2.0,
                              strWidth + 2,
                              bgHeight);
                bgRects.push_back(bgRect);
                // 将背景矩形等分为三行，每行居中绘制一个通道的数值
                double rowHeight = bgRect.height() / 3.0;
                textRects.push_back(QRectF(bgRect.x(), bgRect.y(),                    bgRect.width(), rowHeight));
                textIndices.push_back(grayOrR);
                textRects.push_back(QRectF(bgRect.x(), bgRect.y() + rowHeight,        bgRect.width(), rowHeight));
                textIndices.push_back(g);
                textRects.push_back(QRectF(bgRect.x(), bgRect.y() + rowHeight * 2.0,  bgRect.width(), rowHeight));
                textIndices.push_back(b);
            }
            screenX += dx;
        }
        screenY += dy;
    }

    // ---- 批量绘制背景矩形 ----
    painter.setPen(Qt::NoPen);
    painter.setBrush(QBrush(Qt::gray));
    painter.drawRects(bgRects);

    // ---- 批量绘制文字（居中） ----
    painter.setPen(Qt::black);
    painter.setBrush(Qt::NoBrush);
    for (int i = 0; i < textRects.size(); ++i) {
        painter.drawText(textRects[i], Qt::AlignCenter, s_numLut[textIndices[i]]);
    }
}

// ==================== 鼠标事件 ====================

void ImageViewWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_doc || m_doc->isNull()) return;

    QPointF screenPos = event->pos();
    QPointF worldPos  = m_transform.screenToWorld(screenPos);

    // ROI 截图模式下，将鼠标事件委托给 RoiSelector
    if (m_roiSelector && m_roiSelector->isActive()) {
        // 更新光标形状
        setCursor(m_roiSelector->cursorShape(screenPos));

        if (m_roiSelector->handleMouseMove(screenPos)) {
            update();
            return;
        }
    }

    // 判断是否处于拖拽状态
    bool isDragging = m_leftPressed || m_middlePressed || m_rightPressed;

    if (isDragging) {
        // 计算拖拽增量并平移图像
        QPointF delta = screenPos - m_lastMousePos;
        m_transform.pan(delta);
        m_lastMousePos = screenPos;
        emit mouseDragged(screenPos, worldPos);
        emit transformChanged();
    } else {
        // 悬浮状态：更新鼠标位置和像素值信息
        int wx = static_cast<int>(worldPos.x());
        int wy = static_cast<int>(worldPos.y());

        // 边界检查：确保坐标在图像范围内
        if (wx >= 0 && wx < m_doc->width() && wy >= 0 && wy < m_doc->height()) {
            emit mouseWorldPosChanged(m_doc->pixelValueString(wx, wy));
        }
        emit mouseHovered(screenPos, worldPos);
    }

    update();
}

void ImageViewWidget::mousePressEvent(QMouseEvent* event)
{
    QPointF screenPos = event->pos();
    QPointF worldPos  = m_transform.screenToWorld(screenPos);
    m_lastMousePos    = screenPos;

    // ROI 截图模式下，将鼠标事件委托给 RoiSelector
    if (m_roiSelector && m_roiSelector->isActive()) {
        if (m_roiSelector->handleMousePress(screenPos, event->button())) {
            update();
            return;
        }
    }

    if (event->button() == Qt::LeftButton) {
        m_leftPressed = true;
        emit leftMousePressed(screenPos, worldPos);
    } else if (event->button() == Qt::MiddleButton) {
        m_middlePressed = true;
    } else if (event->button() == Qt::RightButton) {
        m_rightPressed = true;
    }
}

void ImageViewWidget::mouseReleaseEvent(QMouseEvent* event)
{
    QPointF screenPos = event->pos();
    QPointF worldPos  = m_transform.screenToWorld(screenPos);

    // ROI 截图模式下，将鼠标事件委托给 RoiSelector
    if (m_roiSelector && m_roiSelector->isActive()) {
        if (m_roiSelector->handleMouseRelease(screenPos, event->button())) {
            update();
            return;
        }
    }

    if (event->button() == Qt::LeftButton) {
        m_leftPressed = false;
        emit leftMouseReleased(screenPos, worldPos);
    } else if (event->button() == Qt::MiddleButton) {
        m_middlePressed = false;
    } else if (event->button() == Qt::RightButton) {
        m_rightPressed = false;
    }
}

void ImageViewWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (!m_doc || m_doc->isNull()) return;

    // ROI 截图模式下不处理双击
    if (m_roiSelector && m_roiSelector->isActive()) {
        event->ignore();
        return;
    }

    if (event->button() == Qt::LeftButton) {
        // 双击恢复到打开图像时的自适应缩放比例
        fitToView();

        emit scaleChanged(m_transform.scale());
        emit transformChanged();
        update();
    }
}

void ImageViewWidget::wheelEvent(QWheelEvent* event)
{
    if (!m_doc || m_doc->isNull()) return;

    // 获取鼠标在控件中的位置作为缩放焦点
    QPointF mousePt = event->pos();

    // 根据滚轮方向确定放大或缩小
    QPoint angleDelta = event->angleDelta();

    // 忽略纯水平滚动事件（触控板横向滑动），避免误触缩放
    if (angleDelta.y() == 0) {
        event->ignore();
        return;
    }

    bool zoomIn = (angleDelta.y() > 0);

    // 执行缩放
    m_transform.zoom(mousePt, zoomIn);

    // 通知缩放比例变化
    emit scaleChanged(m_transform.scale());
    emit transformChanged();

    update();
}

void ImageViewWidget::resizeEvent(QResizeEvent* event)
{
    if (m_doc && !m_doc->isNull() && m_oldSize.isValid()) {
        // 计算控件中心点的偏移量，平移图像使中心点保持不变
        QPointF oldCenter(m_oldSize.width() / 2.0, m_oldSize.height() / 2.0);
        QPointF newCenter(width() / 2.0, height() / 2.0);
        m_transform.pan(newCenter - oldCenter);
        emit transformChanged();
    }

    m_oldSize = event->size();
    QWidget::resizeEvent(event);
}
