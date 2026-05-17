#include "ImageDocument.h"
#include <cmath>

ImageDocument::ImageDocument()
    : m_channelCount(0)
{
}

ImageDocument::ImageDocument(const QString& filename)
    : m_channelCount(0)
{
    load(filename);
}

bool ImageDocument::load(const QString& filename)
{
    // 尝试加载图片文件
    m_image.load(filename);

    // 重置灰度统计缓存
    m_statsValid = false;

    if (m_image.isNull()) {
        m_channelCount = 0;
        return false;
    }

    // 根据图片格式自动检测通道数
    updateChannelCount();
    return true;
}

bool ImageDocument::isNull() const
{
    return m_image.isNull();
}

int ImageDocument::width() const
{
    return m_image.width();
}

int ImageDocument::height() const
{
    return m_image.height();
}

int ImageDocument::channelCount() const
{
    return m_channelCount;
}

QImage::Format ImageDocument::format() const
{
    return m_image.format();
}

QRgb ImageDocument::pixel(int x, int y) const
{
    return m_image.pixel(x, y);
}

const uchar* ImageDocument::scanLine(int y) const
{
    return m_image.constScanLine(y);
}

int ImageDocument::bytesPerLine() const
{
    return m_image.bytesPerLine();
}

QString ImageDocument::pixelValueString(int x, int y) const
{
    if (m_image.isNull()) return QString();

    QRgb pixValue = m_image.pixel(x, y);

    if (m_channelCount == 1) {
        // 灰度图像：显示坐标和灰度值
        return "[" + QString::number(x) + "," + QString::number(y)
               + "]---" + QString::number(qGray(pixValue));
    } else {
        // RGB图像：显示坐标和 R,G,B 三通道值
        return "[" + QString::number(x) + "," + QString::number(y)
               + "]---[" + QString::number(qRed(pixValue))
               + "," + QString::number(qGreen(pixValue))
               + "," + QString::number(qBlue(pixValue)) + "]";
    }
}

ImageStats ImageDocument::imageStatistics() const
{
    if (m_statsValid)
        return m_cachedStats;

    ImageStats stats;
    stats.channelCount = m_channelCount;

    if (m_image.isNull()) {
        m_statsValid = true;
        m_cachedStats = stats;
        return stats;
    }

    const int w = m_image.width();
    const int h = m_image.height();
    const qint64 totalPixels = qint64(w) * h;

    const QImage::Format fmt = m_image.format();
    const bool isGrayscale8 = (fmt == QImage::Format_Grayscale8);
    const bool isIndexed8    = (fmt == QImage::Format_Indexed8);
    const bool isMono        = (fmt == QImage::Format_Mono);
    const QVector<QRgb> colorTable = isIndexed8 ? m_image.colorTable() : QVector<QRgb>();
    const bool isRgb = (!isGrayscale8 && !isIndexed8 && !isMono);

    // 单遍扫描：同时计算 min/max/sum/sumSq
    qint64 sumGray = 0;
    qint64 sumSqGray = 0;
    int minGray = 255, maxGray = 0;

    qint64 sumR = 0, sumG = 0, sumB = 0;
    qint64 sumSqR = 0, sumSqG = 0, sumSqB = 0;
    int minR = 255, maxR = 0, minG = 255, maxG = 0, minB = 255, maxB = 0;

    for (int y = 0; y < h; ++y) {
        const uchar* line = m_image.constScanLine(y);

        if (isGrayscale8) {
            for (int x = 0; x < w; ++x) {
                int v = line[x];
                sumGray += v;
                sumSqGray += qint64(v) * v;
                if (v < minGray) minGray = v;
                if (v > maxGray) maxGray = v;
            }
        } else if (isMono) {
            for (int x = 0; x < w; ++x) {
                int v = (line[x / 8] & (0x80 >> (x % 8))) ? 0 : 255;
                sumGray += v;
                sumSqGray += qint64(v) * v;
                if (v < minGray) minGray = v;
                if (v > maxGray) maxGray = v;
            }
        } else if (isIndexed8) {
            for (int x = 0; x < w; ++x) {
                QRgb c = colorTable[line[x]];
                int rv = qRed(c), gv = qGreen(c), bv = qBlue(c);
                int gray = qGray(c);
                sumGray += gray; sumSqGray += qint64(gray) * gray;
                if (gray < minGray) minGray = gray;
                if (gray > maxGray) maxGray = gray;
                sumR += rv; sumSqR += qint64(rv) * rv;
                sumG += gv; sumSqG += qint64(gv) * gv;
                sumB += bv; sumSqB += qint64(bv) * bv;
                if (rv < minR) minR = rv; if (rv > maxR) maxR = rv;
                if (gv < minG) minG = gv; if (gv > maxG) maxG = gv;
                if (bv < minB) minB = bv; if (bv > maxB) maxB = bv;
            }
        } else {
            // RGB32 / ARGB32
            const QRgb* pxLine = reinterpret_cast<const QRgb*>(line);
            for (int x = 0; x < w; ++x) {
                QRgb c = pxLine[x];
                int rv = qRed(c), gv = qGreen(c), bv = qBlue(c);
                int gray = qGray(rv, gv, bv);
                sumGray += gray; sumSqGray += qint64(gray) * gray;
                if (gray < minGray) minGray = gray;
                if (gray > maxGray) maxGray = gray;
                sumR += rv; sumSqR += qint64(rv) * rv;
                sumG += gv; sumSqG += qint64(gv) * gv;
                sumB += bv; sumSqB += qint64(bv) * bv;
                if (rv < minR) minR = rv; if (rv > maxR) maxR = rv;
                if (gv < minG) minG = gv; if (gv > maxG) maxG = gv;
                if (bv < minB) minB = bv; if (bv > maxB) maxB = bv;
            }
        }
    }

    stats.gray.minVal = minGray;
    stats.gray.maxVal = maxGray;
    stats.gray.mean = double(sumGray) / totalPixels;
    // 方差 = E[X²] - (E[X])²
    double varGray = double(sumSqGray) / totalPixels - stats.gray.mean * stats.gray.mean;
    stats.gray.stdDev = std::sqrt(varGray > 0 ? varGray : 0.0);

    if (isRgb || isIndexed8) {
        stats.r.minVal = minR; stats.r.maxVal = maxR; stats.r.mean = double(sumR) / totalPixels;
        double varR = double(sumSqR) / totalPixels - stats.r.mean * stats.r.mean;
        stats.r.stdDev = std::sqrt(varR > 0 ? varR : 0.0);

        stats.g.minVal = minG; stats.g.maxVal = maxG; stats.g.mean = double(sumG) / totalPixels;
        double varG = double(sumSqG) / totalPixels - stats.g.mean * stats.g.mean;
        stats.g.stdDev = std::sqrt(varG > 0 ? varG : 0.0);

        stats.b.minVal = minB; stats.b.maxVal = maxB; stats.b.mean = double(sumB) / totalPixels;
        double varB = double(sumSqB) / totalPixels - stats.b.mean * stats.b.mean;
        stats.b.stdDev = std::sqrt(varB > 0 ? varB : 0.0);
    }

    m_statsValid = true;
    m_cachedStats = stats;
    return stats;
}

QImage ImageDocument::copy(const QRect& rect) const
{
    return m_image.copy(rect);
}

const QImage& ImageDocument::image() const
{
    return m_image;
}

void ImageDocument::updateChannelCount()
{
    // 单通道格式判定：
    // - Format_Mono:       1位每像素的单色图
    // - Format_Indexed8:   8位索引色图（通常为灰度调色板）
    // - Format_Grayscale8: 8位灰度图
    if (m_image.format() == QImage::Format_Mono
        || m_image.format() == QImage::Format_Indexed8
        || m_image.format() == QImage::Format_Grayscale8) {
        m_channelCount = 1;
    } else {
        m_channelCount = 3;
    }
}
