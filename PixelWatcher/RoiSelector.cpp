#include "RoiSelector.h"
#include "ImageViewWidget.h"
#include <QPainter>

RoiSelector::RoiSelector(ImageViewWidget* view, QObject* parent)
    : QObject(parent)
    , m_view(view)
{
}

void RoiSelector::setActive(bool active)
{
    m_active = active;
    if (!active) {
        // 停用时清除所有选区和手柄状态
        m_ltWorld = m_rbWorld = QPointF();
        m_ltScreen = m_rbScreen = QPointF();
        m_adjType = ADJ_SLID;
        m_ltCtrl = m_mtCtrl = m_rtCtrl = QRectF();
        m_lmCtrl = m_rmCtrl = QRectF();
        m_lbCtrl = m_mbCtrl = m_rbCtrl = QRectF();
    }
}

bool RoiSelector::isActive() const
{
    return m_active;
}

void RoiSelector::startSelection(const QPointF& screenPos)
{
    // 初始化选区：左上角为鼠标位置，右下角待拖拽确定
    m_ltScreen = screenPos;
    m_ltWorld  = m_view->transform().screenToWorld(screenPos);
    m_adjType  = ADJ_SLID;
}

void RoiSelector::updateSelection(const QPointF& screenPos)
{
    adjustSelectionRect(screenPos);

    // 将屏幕坐标同步到世界坐标
    syncScreenToWorld();

    // 更新8个调整手柄的位置
    updateControlRects();

    // 通知外部选区发生变化
    emit selectionChanged(selectionWorldRect());
}

void RoiSelector::finishSelection()
{
    // 将屏幕坐标同步到世界坐标
    syncScreenToWorld();

    // 发射选区完成信号
    QRect worldRect = selectionWorldRect();
    emit selectionFinished(worldRect);
}

void RoiSelector::resetSelection()
{
    // 清除所有选区坐标
    m_ltScreen = QPointF(0, 0);
    m_rbScreen = QPointF(0, 0);
    m_ltWorld  = QPointF(0, 0);
    m_rbWorld  = QPointF(0, 0);

    emit selectionChanged(QRect(0, 0, 0, 0));
}

void RoiSelector::setSelection(const QRect& worldRect)
{
    // 从世界坐标设置选区
    m_ltWorld = worldRect.topLeft();
    m_rbWorld = worldRect.bottomRight();

    // 同步到屏幕坐标
    syncWorldToScreen();

    // 更新调整手柄
    updateControlRects();
}

QRect RoiSelector::selectionWorldRect() const
{
    // 规范化矩形：确保左上角坐标小于右下角坐标
    return QRect(QPoint(qMin(m_ltWorld.x(), m_rbWorld.x()),
                        qMin(m_ltWorld.y(), m_rbWorld.y())),
                 QPoint(qMax(m_ltWorld.x(), m_rbWorld.x()),
                        qMax(m_ltWorld.y(), m_rbWorld.y())));
}

QRectF RoiSelector::selectionScreenRect() const
{
    return QRectF(QPointF(qMin(m_ltScreen.x(), m_rbScreen.x()),
                          qMin(m_ltScreen.y(), m_rbScreen.y())),
                  QPointF(qMax(m_ltScreen.x(), m_rbScreen.x()),
                          qMax(m_ltScreen.y(), m_rbScreen.y())));
}

// ==================== 绘制叠加层 ====================

void RoiSelector::paintOverlay(QPainter& painter)
{
    if (!m_active) return;

    ImageDocument* doc = m_view->imageDocument();
    if (!doc || doc->isNull()) return;

    // 1. 绘制半透明黑色蒙层（覆盖整个图像区域）
    QPointF picLt = m_view->transform().worldToScreen(QPointF(0, 0));
    QPointF picRb = m_view->transform().worldToScreen(QPointF(doc->width(), doc->height()));
    QRect w_picRect(picLt.toPoint(), picRb.toPoint());

    painter.setBrush(QBrush(QColor(0, 0, 0, 100)));
    painter.drawRect(w_picRect);

    // 2. 绘制选中区域的原始图像（从蒙层中"挖洞"显示原图）
    QRectF wSelection = selectionScreenRect();
    QRect worldSel = selectionWorldRect();
    if (!worldSel.isEmpty()) {
        QImage targetImage = doc->copy(worldSel);
        painter.drawImage(wSelection, targetImage);
    }

    // 3. 绘制虚线蓝色选区边框
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen;
    pen.setBrush(QBrush(QColor(162, 216, 234, 255)));
    pen.setStyle(Qt::DashLine);
    pen.setWidth(5);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.drawRect(wSelection);
}

// ==================== 鼠标事件处理 ====================

bool RoiSelector::handleMousePress(const QPointF& screenPos, Qt::MouseButton button)
{
    if (!m_active) return false;

    if (button == Qt::LeftButton) {
        m_leftPressed = true;
        m_lastMousePos = screenPos;

        // 检测鼠标位置对应的调整类型
        m_adjType = detectAdjType(screenPos);

        // 如果是初始拖拽模式，设置起点
        if (m_adjType == ADJ_SLID) {
            m_ltScreen = screenPos;
            m_ltWorld  = m_view->transform().screenToWorld(screenPos);
        }
        return true;
    }
    else if (button == Qt::RightButton) {
        // 右键用于平移（与普通模式中键平移等效）
        m_rightPressed = true;
        m_lastMousePos = screenPos;
        return true;
    }

    return false;
}

bool RoiSelector::handleMouseMove(const QPointF& screenPos)
{
    if (!m_active) return false;

    if (m_leftPressed) {
        // 左键按下状态：更新选区
        updateSelection(screenPos);
        return true;
    }
    else if (m_rightPressed) {
        // 右键按下状态：平移整个视图
        QPointF delta = screenPos - m_lastMousePos;
        m_view->transform().pan(delta);
        m_lastMousePos = screenPos;

        // 平移后需要重新同步选区屏幕坐标
        syncWorldToScreen();
        updateControlRects();

        // 通知外部变换已变化（用于 ComparePanel 同步）
        emit m_view->transformChanged();
        return true;
    }

    // 悬浮状态：仅更新光标形状（由外部调用 cursorShape() 获取）
    return false;
}

bool RoiSelector::handleMouseRelease(const QPointF& screenPos, Qt::MouseButton button)
{
    if (!m_active) return false;

    if (button == Qt::LeftButton) {
        m_leftPressed = false;
        m_adjType = ADJ_SLID;

        // 选区操作完成，通知外部
        finishSelection();
        return true;
    }
    else if (button == Qt::RightButton) {
        m_rightPressed = false;
        return true;
    }

    return false;
}

Qt::CursorShape RoiSelector::cursorShape(const QPointF& screenPos) const
{
    if (!m_active) return Qt::ArrowCursor;

    // 检测手柄位置，返回对应的光标形状
    if (m_ltCtrl.contains(screenPos) || m_rbCtrl.contains(screenPos))
        return Qt::SizeFDiagCursor;     // 左上/右下角：对角线缩放
    if (m_rtCtrl.contains(screenPos) || m_lbCtrl.contains(screenPos))
        return Qt::SizeBDiagCursor;     // 右上/左下角：反对角线缩放
    if (m_mtCtrl.contains(screenPos) || m_mbCtrl.contains(screenPos))
        return Qt::SizeVerCursor;       // 上中/下中：垂直缩放
    if (m_lmCtrl.contains(screenPos) || m_rmCtrl.contains(screenPos))
        return Qt::SizeHorCursor;       // 左中/右中：水平缩放

    // 选区内部：移动光标
    QRectF selRect = selectionScreenRect();
    if (selRect.contains(screenPos)) {
        // 仅在选区中心区域（20%~80%）才视为移动操作
        QRectF innerRect(selRect.topLeft() + QPointF(0.2 * selRect.width(), 0.2 * selRect.height()),
                         selRect.size() * 0.6);
        if (innerRect.contains(screenPos))
            return Qt::SizeAllCursor;
    }

    return Qt::ArrowCursor;
}

// ==================== 私有方法 ====================

void RoiSelector::updateControlRects()
{
    QRectF sel = selectionScreenRect();
    qreal hw = sel.width()  * HANDLE_RATIO;   // 水平方向手柄半宽
    qreal vh = sel.height() * HANDLE_RATIO;    // 垂直方向手柄半高

    // 8个调整手柄：每个手柄为正方形区域，中心在选区边缘/角点上
    m_ltCtrl = QRectF(sel.topLeft()     - QPointF(hw, vh),    QSize(hw * 2, vh * 2));
    m_rtCtrl = QRectF(sel.topRight()    - QPointF(hw, vh),    QSize(hw * 2, vh * 2));
    m_lbCtrl = QRectF(sel.bottomLeft()  - QPointF(hw, vh),    QSize(hw * 2, vh * 2));
    m_rbCtrl = QRectF(sel.bottomRight() - QPointF(hw, vh),    QSize(hw * 2, vh * 2));

    m_mtCtrl = QRectF(sel.topLeft()     + QPointF(hw, -vh),   QSize(hw * 6, vh * 2));
    m_mbCtrl = QRectF(sel.bottomLeft()  + QPointF(hw, -vh),   QSize(hw * 6, vh * 2));
    m_lmCtrl = QRectF(sel.topLeft()     + QPointF(-hw, vh),   QSize(hw * 2, vh * 6));
    m_rmCtrl = QRectF(sel.topRight()    + QPointF(-hw, vh),   QSize(hw * 2, vh * 6));
}

RoiSelector::AdjType RoiSelector::detectAdjType(const QPointF& screenPos) const
{
    // 按优先级检测：角点 → 边缘 → 选区内部 → 默认

    if (m_ltCtrl.contains(screenPos)) return ADJ_LEFTTOP;
    if (m_rbCtrl.contains(screenPos)) return ADJ_RIGHTBOTTOM;
    if (m_rtCtrl.contains(screenPos)) return ADJ_RIGHTTOP;
    if (m_lbCtrl.contains(screenPos)) return ADJ_LEFTBOTTOM;

    if (m_mtCtrl.contains(screenPos)) return ADJ_MIDTOP;
    if (m_mbCtrl.contains(screenPos)) return ADJ_MIDBOTTOM;
    if (m_lmCtrl.contains(screenPos)) return ADJ_MIDLEFT;
    if (m_rmCtrl.contains(screenPos)) return ADJ_MIDRIGHT;

    // 检测是否在选区内部（仅中心区域视为移动操作）
    QRectF selRect = selectionScreenRect();
    if (selRect.contains(screenPos)) {
        QRectF innerRect(selRect.topLeft() + QPointF(0.2 * selRect.width(), 0.2 * selRect.height()),
                         selRect.size() * 0.6);
        if (innerRect.contains(screenPos))
            return ADJ_MOVE;
    }

    // 默认：开始新的选区拖拽
    return ADJ_SLID;
}

void RoiSelector::adjustSelectionRect(const QPointF& mousePos)
{
    switch (m_adjType) {
    case ADJ_SLID:
        // 初始拖拽：更新右下角
        m_rbScreen = mousePos;
        break;

    case ADJ_MOVE:
        // 整体平移：两个角点同时移动相同增量
        {
            QPointF delta = mousePos - m_lastMousePos;
            m_ltScreen += delta;
            m_rbScreen += delta;
            m_lastMousePos = mousePos;
        }
        break;

    case ADJ_LEFTTOP:
        // 左上角跟随鼠标
        m_ltScreen = mousePos;
        break;

    case ADJ_RIGHTBOTTOM:
        // 右下角跟随鼠标
        m_rbScreen = mousePos;
        break;

    case ADJ_LEFTBOTTOM:
        // 左下角：左边缘取左上角x，下边缘取右下角y
        m_ltScreen += QPointF(mousePos.x() - m_ltScreen.x(), 0);
        m_rbScreen += QPointF(0, mousePos.y() - m_rbScreen.y());
        break;

    case ADJ_RIGHTTOP:
        // 右上角：上边缘取左上角y，右边缘取右下角x
        m_ltScreen += QPointF(0, mousePos.y() - m_ltScreen.y());
        m_rbScreen += QPointF(mousePos.x() - m_rbScreen.x(), 0);
        break;

    case ADJ_MIDTOP:
        // 上中：仅调整上边缘
        m_ltScreen += QPointF(0, mousePos.y() - m_ltScreen.y());
        break;

    case ADJ_MIDBOTTOM:
        // 下中：仅调整下边缘
        m_rbScreen += QPointF(0, mousePos.y() - m_rbScreen.y());
        break;

    case ADJ_MIDLEFT:
        // 左中：仅调整左边缘
        m_ltScreen += QPointF(mousePos.x() - m_ltScreen.x(), 0);
        break;

    case ADJ_MIDRIGHT:
        // 右中：仅调整右边缘
        m_rbScreen += QPointF(mousePos.x() - m_rbScreen.x(), 0);
        break;
    }
}

void RoiSelector::syncScreenToWorld()
{
    m_ltWorld = m_view->transform().screenToWorld(m_ltScreen);
    m_rbWorld = m_view->transform().screenToWorld(m_rbScreen);
}

void RoiSelector::syncWorldToScreen()
{
    m_ltScreen = m_view->transform().worldToScreen(m_ltWorld);
    m_rbScreen = m_view->transform().worldToScreen(m_rbWorld);
}
