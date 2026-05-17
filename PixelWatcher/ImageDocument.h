#pragma once

#include <QImage>
#include <QString>
#include <QRect>
#include <QColor>

/**
 * @brief 单通道统计信息结构体
 * 包含最小值、最大值、均值和标准差。
 */
struct ChannelStats {
    int minVal = 0;       ///< 最小值
    int maxVal = 0;       ///< 最大值
    double mean = 0.0;    ///< 均值
    double stdDev = 0.0;  ///< 标准差
};

/**
 * @brief 图像统计信息结构体
 * 灰度图像只填充 gray，RGB 图像额外填充 r/g/b 三个通道。
 */
struct ImageStats {
    ChannelStats gray;    ///< 灰度统计（灰度图或 RGB 转灰度）
    ChannelStats r;       ///< R 通道统计（仅 RGB 图像）
    ChannelStats g;       ///< G 通道统计（仅 RGB 图像）
    ChannelStats b;       ///< B 通道统计（仅 RGB 图像）
    int channelCount = 1; ///< 通道数（1 或 3）
};

/**
 * @brief 图片数据模型类
 *
 * 封装图片数据及其元信息（尺寸、通道数、格式等），
 * 提供像素值查询和子区域复制接口。
 * 将图片加载与通道检测逻辑从视图层中解耦，
 * 使图片数据可以在多个视图间共享。
 */
class ImageDocument
{
public:
    /**
     * @brief 构造空文档
     * 创建一个不包含任何图片的空文档，isNull() 返回 true。
     */
    ImageDocument();

    /**
     * @brief 从文件加载图片
     * @param filename 图片文件路径
     * 加载图片并自动检测通道数量（1=灰度/单通道，3=RGB三通道）。
     */
    explicit ImageDocument(const QString& filename);

    /**
     * @brief 从文件加载图片
     * @param filename 图片文件路径
     * @return 加载成功返回 true，文件不存在或格式不支持返回 false
     */
    bool load(const QString& filename);

    /**
     * @brief 图片是否为空
     * @return 未加载图片或加载失败时返回 true
     */
    bool isNull() const;

    /** @return 图片宽度（像素） */
    int width() const;

    /** @return 图片高度（像素） */
    int height() const;

    /**
     * @brief 获取通道数量
     * @return 1 表示灰度/单通道图像，3 表示 RGB 三通道图像
     *
     * 判定规则：
     * - Format_Mono / Format_Indexed8 / Format_Grayscale8 → 1 通道
     * - 其他格式 → 3 通道
     */
    int channelCount() const;

    /** @return 图片的底层 QImage 格式 */
    QImage::Format format() const;

    /**
     * @brief 获取指定位置的像素值
     * @param x 横坐标（图像坐标系）
     * @param y 纵坐标（图像坐标系）
     * @return QRgb 像素值，可通过 qGray/qRed/qGreen/qBlue 提取各通道
     * @note 调用者需确保坐标在图像范围内
     */
    QRgb pixel(int x, int y) const;

    /**
     * @brief 获取指定行数据的只读指针
     * @param y 行号（图像坐标系）
     * @return 指向该行首像素的 const 数据指针
     * 比 pixel() 快得多，跳过边界检查和格式转换。
     * 调用者需确保行号在有效范围内，并通过 bytesPerLine() 计算偏移。
     */
    const uchar* scanLine(int y) const;

    /** @return 每行字节数（含对齐填充），用于 scanLine 步进计算 */
    int bytesPerLine() const;

    /**
     * @brief 获取像素值的可读字符串
     * @param x 横坐标（图像坐标系）
     * @param y 纵坐标（图像坐标系）
     * @return 格式化字符串：
     *   - 灰度图像: "[x,y]---灰度值"
     *   - RGB图像:  "[x,y]---[R,G,B]"
     * 用于状态栏显示鼠标位置及像素值。
     */
    QString pixelValueString(int x, int y) const;

    /**
     * @brief 计算图像统计信息
     * @return ImageStats 结构体
     * 灰度图只填充 gray 字段，RGB 图额外填充 r/g/b 各通道。
     * 结果会被缓存，同一图像只计算一次。
     */
    ImageStats imageStatistics() const;

    /**
     * @brief 复制图像的子区域
     * @param rect 要复制的矩形区域（图像坐标系）
     * @return 子区域的新 QImage 对象
     */
    QImage copy(const QRect& rect) const;

    /**
     * @brief 获取底层 QImage 的常量引用
     * @return QImage 常量引用，用于直接传递给 QPainter::drawImage 等
     */
    const QImage& image() const;

private:
    /**
     * @brief 根据图片格式更新通道数
     * 检测 QImage::Format 并设置 m_channelCount：
     * - Format_Mono / Format_Indexed8 / Format_Grayscale8 → 1
     * - 其他格式 → 3
     */
    void updateChannelCount();

    QImage m_image;          ///< 底层图片数据
    int m_channelCount = 0;  ///< 通道数量（1 或 3），0 表示未加载
    mutable bool m_statsValid = false;       ///< 统计信息是否已缓存
    mutable ImageStats m_cachedStats;        ///< 缓存的统计结果
};
