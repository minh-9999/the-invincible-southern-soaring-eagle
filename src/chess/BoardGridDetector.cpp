#include "BoardGridDetector.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{

constexpr int kCols = 9;
constexpr int kRows = 10;
constexpr int kColIntervals = kCols - 1; // 8
constexpr int kRowIntervals = kRows - 1; // 9

struct Candidate1D
{
    double origin = 0.0;
    double step = 0.0;
    double score = -1e9;
    double lineMean = 0.0;
    double midMean = 0.0;
    double peakRatio = 0.0; // fraction of lines that are clearly stronger than midpoint baseline
    int strongCount = 0;
};

double sampleGray(const std::vector<double>& gray, int w, int h, int x, int y)
{
    x = std::clamp(x, 0, w - 1);
    y = std::clamp(y, 0, h - 1);
    return gray[y * w + x];
}

double medianValue(std::vector<double> vals)
{
    if (vals.empty())
        return 0.0;
    const size_t n = vals.size() / 2;
    std::nth_element(vals.begin(), vals.begin() + static_cast<ptrdiff_t>(n), vals.end());
    return vals[n];
}

double localMax(const std::vector<double>& profile, int idx, int radius)
{
    const int n = static_cast<int>(profile.size());
    const int lo = std::max(0, idx - radius);
    const int hi = std::min(n - 1, idx + radius);
    double best = profile[lo];
    for (int i = lo + 1; i <= hi; ++i)
    {
        if (profile[i] > best)
            best = profile[i];
    }
    return best;
}

double localMean(const std::vector<double>& profile, int idx, int radius)
{
    const int n = static_cast<int>(profile.size());
    const int lo = std::max(0, idx - radius);
    const int hi = std::min(n - 1, idx + radius);
    double sum = 0.0;
    int count = 0;
    for (int i = lo; i <= hi; ++i)
    {
        sum += profile[i];
        ++count;
    }
    return count > 0 ? sum / count : 0.0;
}

/**
 * @brief Normalize profile by subtracting a smooth local baseline so that
 *        broad shadows, wood gradients, and river text don't drown out thin lines.
 */
std::vector<double> highPassProfile(const std::vector<double>& raw, int halfWin)
{
    const int n = static_cast<int>(raw.size());
    std::vector<double> out(n, 0.0);
    std::vector<double> prefix(n + 1, 0.0);
    for (int i = 0; i < n; ++i)
    {
        prefix[i + 1] = prefix[i] + raw[i];
    }
    for (int i = 0; i < n; ++i)
    {
        const int lo = std::max(0, i - halfWin);
        const int hi = std::min(n - 1, i + halfWin);
        const double mean = (prefix[hi + 1] - prefix[lo]) / std::max(1, hi - lo + 1);
        out[i] = std::max(0.0, raw[i] - mean);
    }
    return out;
}

/**
 * @brief Evaluate how well a regular comb of `numLines` equally spaced positions
 *        starting at `origin` with interval `step` fits `profile`.
 */
Candidate1D scoreComb(const std::vector<double>& hp, const std::vector<double>& raw, int numLines,
                      double origin, double step, double globalMed)
{
    Candidate1D res;
    res.origin = origin;
    res.step = step;

    const int n = static_cast<int>(hp.size());
    const double last = origin + (numLines - 1) * step;
    if (origin < 1.0 || last > n - 2.0)
    {
        return res;
    }

    const int searchR = std::max(1, std::min(3, static_cast<int>(std::round(step * 0.045))));
    const int midR = std::max(1, static_cast<int>(std::round(step * 0.12)));

    std::vector<double> linePeaks;
    linePeaks.reserve(numLines);
    double sumHpLine = 0.0;
    double sumRawLine = 0.0;
    double sumRawMid = 0.0;
    double sumHpMid = 0.0;

    for (int i = 0; i < numLines; ++i)
    {
        const int pos = static_cast<int>(std::round(origin + i * step));
        const double pHp = localMax(hp, pos, searchR);
        const double pRaw = localMax(raw, pos, searchR);
        linePeaks.push_back(pHp);
        sumHpLine += pHp;
        sumRawLine += pRaw;
    }

    for (int i = 0; i < numLines - 1; ++i)
    {
        const int mid = static_cast<int>(std::round(origin + (i + 0.5) * step));
        sumHpMid += localMean(hp, mid, midR);
        sumRawMid += localMean(raw, mid, midR);
    }

    const double lineHpMean = sumHpLine / numLines;
    const double midHpMean = sumHpMid / (numLines - 1);
    const double lineRawMean = sumRawLine / numLines;
    const double midRawMean = sumRawMid / (numLines - 1);

    // Count how many lines are clearly above both midpoint and baseline noise
    const double threshold = std::max(1.5, std::max(globalMed * 0.25, midHpMean * 1.8));
    int strong = 0;
    for (double v : linePeaks)
    {
        if (v > threshold)
            ++strong;
    }

    // Use median peak as a robustness bonus (prevents 1-2 thick outer borders from dominating)
    const double medPeak = medianValue(linePeaks);
    // Slight bonus if the endpoints (outer grid lines) are genuinely strong
    const double endBonus =
        (linePeaks.front() > threshold && linePeaks.back() > threshold) ? 0.15 : 0.0;

    // Penalize if midpoint between lines is nearly as bright as lines (pure noise/wood grain)
    const double contrastRatio = (lineRawMean - midRawMean) / std::max(1.0, globalMed);

    res.lineMean = lineRawMean;
    res.midMean = midRawMean;
    res.strongCount = strong;
    res.peakRatio = static_cast<double>(strong) / numLines;

    // Combined score favoring: evenly spaced high peaks, low midpoints, high fraction of lines
    // present
    res.score = (lineHpMean * 0.55 + medPeak * 0.45 - midHpMean * 0.90) *
                    (0.4 + 0.6 * res.peakRatio + endBonus) +
                std::max(0.0, contrastRatio) * 1.5;

    return res;
}

/**
 * @brief Collect top comb candidates over the valid span inside a 1D projection profile.
 */
std::vector<Candidate1D> searchCombs(const std::vector<double>& hp, const std::vector<double>& raw,
                                     int numLines, int contentStart, int contentEnd,
                                     double minSpanRatio, double maxSpanRatio)
{
    const int intervals = numLines - 1;
    const double contentLen = static_cast<double>(contentEnd - contentStart);
    const double minStep = (contentLen * minSpanRatio) / intervals;
    const double maxStep = (contentLen * maxSpanRatio) / intervals;
    const double globalMed = medianValue(raw);

    std::vector<Candidate1D> all;
    const double stepInc = std::max(0.5, contentLen / 400.0);

    // Coarse search
    for (double step = minStep; step <= maxStep; step += stepInc)
    {
        const double span = step * intervals;
        const double maxOrigin = contentEnd - span;
        const double originInc = std::max(1.0, contentLen / 220.0);
        for (double origin = contentStart; origin <= maxOrigin; origin += originInc)
        {
            Candidate1D c = scoreComb(hp, raw, numLines, origin, step, globalMed);
            if (c.score > 0.0)
            {
                all.push_back(c);
            }
        }
    }

    if (all.empty())
    {
        return {};
    }

    std::sort(all.begin(), all.end(),
              [](const Candidate1D& a, const Candidate1D& b) { return a.score > b.score; });

    // Keep diverse top candidates (non-maximum suppression on origin & step)
    std::vector<Candidate1D> top;
    for (const auto& c : all)
    {
        bool duplicate = false;
        for (const auto& kept : top)
        {
            if (std::abs(c.origin - kept.origin) < kept.step * 0.25 &&
                std::abs(c.step - kept.step) < kept.step * 0.06)
            {
                duplicate = true;
                break;
            }
        }
        if (!duplicate)
        {
            top.push_back(c);
            if (top.size() >= 18)
                break;
        }
    }

    // Refine each top candidate locally
    for (auto& c : top)
    {
        Candidate1D best = c;
        for (double ds = -1.5; ds <= 1.5; ds += 0.2)
        {
            const double step = c.step + ds;
            if (step < minStep * 0.9 || step > maxStep * 1.1)
                continue;
            for (double d0 = -4.0; d0 <= 4.0; d0 += 0.5)
            {
                Candidate1D trial = scoreComb(hp, raw, numLines, c.origin + d0, step, globalMed);
                if (trial.score > best.score)
                {
                    best = trial;
                }
            }
        }
        c = best;
    }

    std::sort(top.begin(), top.end(),
              [](const Candidate1D& a, const Candidate1D& b) { return a.score > b.score; });

    return top;
}

/**
 * @brief Refine origin and step using weighted linear regression over local peaks
 *        on the full-resolution projection profile.
 */
void refineLinearFit(const std::vector<double>& profile, int numLines, double& origin, double& step,
                     int searchRadius)
{
    const int n = static_cast<int>(profile.size());
    if (n <= 0)
        return;

    struct Sample
    {
        double idx;
        double pos;
        double w;
    };
    std::vector<Sample> samples;
    samples.reserve(numLines);

    for (int i = 0; i < numLines; ++i)
    {
        const int pred = static_cast<int>(std::round(origin + i * step));
        const int lo = std::max(0, pred - searchRadius);
        const int hi = std::min(n - 1, pred + searchRadius);

        int bestPos = pred;
        double bestVal = -1.0;
        for (int x = lo; x <= hi; ++x)
        {
            if (profile[x] > bestVal)
            {
                bestVal = profile[x];
                bestPos = x;
            }
        }

        // Sub-pixel parabolic refinement around peak
        double subPos = static_cast<double>(bestPos);
        if (bestPos > 0 && bestPos < n - 1)
        {
            const double y1 = profile[bestPos - 1];
            const double y2 = profile[bestPos];
            const double y3 = profile[bestPos + 1];
            const double denom = (y1 - 2.0 * y2 + y3);
            if (std::abs(denom) > 1e-6)
            {
                const double delta = 0.5 * (y1 - y3) / denom;
                if (std::abs(delta) < 1.0)
                {
                    subPos += delta;
                }
            }
        }

        if (bestVal > 0.0)
        {
            samples.push_back({static_cast<double>(i), subPos, bestVal});
        }
    }

    if (static_cast<int>(samples.size()) < numLines / 2)
        return;

    // Weighted linear regression: pos = origin + i * step
    double sw = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
    for (const auto& s : samples)
    {
        sw += s.w;
        sx += s.w * s.idx;
        sy += s.w * s.pos;
        sxx += s.w * s.idx * s.idx;
        sxy += s.w * s.idx * s.pos;
    }
    const double det = sw * sxx - sx * sx;
    if (std::abs(det) > 1e-6)
    {
        const double newStep = (sw * sxy - sx * sy) / det;
        const double newOrigin = (sy - newStep * sx) / sw;
        // Sanity check: don't drift wildly
        if (std::abs(newStep - step) <= step * 0.05 &&
            std::abs(newOrigin - origin) <= searchRadius * 1.5)
        {
            origin = newOrigin;
            step = newStep;
        }
    }
}

/**
 * @brief Build horizontal and vertical ridge-energy profiles over a given image region.
 */
void buildRidgeProfiles(const std::vector<double>& gray, int w, int h, const QRect& content,
                        std::vector<double>& projX, std::vector<double>& projY)
{
    projX.assign(w, 0.0);
    projY.assign(h, 0.0);

    // Sampling band for vertical lines: avoid top/bottom 10% (outer frame / coordinate labels)
    const int vyStart = content.top() + static_cast<int>(content.height() * 0.12);
    const int vyEnd = content.bottom() - static_cast<int>(content.height() * 0.12);
    // Skip middle river band where inner vertical lines are broken
    const int riverTop = content.top() + static_cast<int>(content.height() * 0.44);
    const int riverBot = content.top() + static_cast<int>(content.height() * 0.56);

    // Sampling band for horizontal lines: use middle 76% of width (avoid side frames & corner
    // dragons)
    const int hxStart = content.left() + static_cast<int>(content.width() * 0.12);
    const int hxEnd = content.right() - static_cast<int>(content.width() * 0.12);

    // Adaptive offset for ridge filter (captures lines of width 1..4 px)
    const int d = std::clamp(std::min(content.width(), content.height()) / 180, 2, 4);

    // Vertical line profile projX[x]
    int vCount = 0;
    for (int y = vyStart; y <= vyEnd; ++y)
    {
        if (y >= riverTop && y <= riverBot)
            continue;
        ++vCount;
    }
    const double vNorm = std::max(1, vCount);

    for (int x = content.left(); x <= content.right(); ++x)
    {
        double sum = 0.0;
        for (int y = vyStart; y <= vyEnd; ++y)
        {
            if (y >= riverTop && y <= riverBot)
                continue;

            const double c = sampleGray(gray, w, h, x, y);
            const double l = sampleGray(gray, w, h, x - d, y);
            const double r = sampleGray(gray, w, h, x + d, y);

            // Ridge responds to BOTH dark lines AND bright lines; gradient helps embossed lines
            const double ridge = std::min(std::abs(c - l), std::abs(c - r));
            const double grad = 0.35 * std::abs(r - l);
            sum += std::max(ridge, grad);
        }
        projX[x] = sum / vNorm;
    }

    // Horizontal line profile projY[y]
    const double hNorm = std::max(1, hxEnd - hxStart + 1);
    for (int y = content.top(); y <= content.bottom(); ++y)
    {
        double sum = 0.0;
        for (int x = hxStart; x <= hxEnd; ++x)
        {
            const double c = sampleGray(gray, w, h, x, y);
            const double u = sampleGray(gray, w, h, x, y - d);
            const double dn = sampleGray(gray, w, h, x, y + d);
            const double ridge = std::min(std::abs(c - u), std::abs(c - dn));
            const double grad = 0.35 * std::abs(dn - u);
            sum += std::max(ridge, grad);
        }
        projY[y] = sum / hNorm;
    }
}

std::vector<double> imageToGray(const QImage& img)
{
    const int w = img.width();
    const int h = img.height();
    std::vector<double> gray(static_cast<size_t>(w) * h, 0.0);
    for (int y = 0; y < h; ++y)
    {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        for (int x = 0; x < w; ++x)
        {
            const QRgb p = line[x];
            gray[y * w + x] = 0.299 * qRed(p) + 0.587 * qGreen(p) + 0.114 * qBlue(p);
        }
    }
    return gray;
}

} // namespace

// -----------------------------------------------------------------------------

QRect BoardGridDetector::findOpaqueContentRect(const QImage& argbImage)
{
    const int w = argbImage.width();
    const int h = argbImage.height();
    if (w <= 0 || h <= 0)
        return QRect();

    int minX = w, minY = h, maxX = -1, maxY = -1;
    // Ignore soft outer drop shadows (low alpha)
    constexpr int kAlphaThreshold = 210;

    for (int y = 0; y < h; ++y)
    {
        const QRgb* line = reinterpret_cast<const QRgb*>(argbImage.constScanLine(y));
        for (int x = 0; x < w; ++x)
        {
            if (qAlpha(line[x]) >= kAlphaThreshold)
            {
                if (x < minX)
                    minX = x;
                if (x > maxX)
                    maxX = x;
                if (y < minY)
                    minY = y;
                if (y > maxY)
                    maxY = y;
            }
        }
    }

    if (maxX <= minX || maxY <= minY)
    {
        return QRect(0, 0, w, h);
    }
    return QRect(minX, minY, maxX - minX + 1, maxY - minY + 1);
}

QColor BoardGridDetector::pickContrastLineColor(const QImage& image, const QRect& contentRect)
{
    if (image.isNull() || contentRect.isEmpty())
    {
        return Qt::black;
    }

    const int stepX = std::max(1, contentRect.width() / 24);
    const int stepY = std::max(1, contentRect.height() / 24);

    double sumLum = 0.0;
    int count = 0;
    for (int y = contentRect.top(); y <= contentRect.bottom(); y += stepY)
    {
        for (int x = contentRect.left(); x <= contentRect.right(); x += stepX)
        {
            const QColor c = image.pixelColor(x, y);
            if (c.alpha() < 200)
                continue;
            sumLum += 0.299 * c.red() + 0.587 * c.green() + 0.114 * c.blue();
            ++count;
        }
    }

    const double avgLum = count > 0 ? sumLum / count : 180.0;
    // Dark wood background -> crisp warm gold/cream lines; Light wood background -> dark
    // charcoal/black lines
    return (avgLum < 115.0) ? QColor(235, 220, 175) : QColor(30, 20, 12);
}

bool BoardGridDetector::tryLoadBoardConfig(const QString& imagePath, bool& hasNeedDrawFlag,
                                           bool& needDrawLine, bool& hasLineColor,
                                           QColor& lineColor)
{
    hasNeedDrawFlag = false;
    hasLineColor = false;

    if (imagePath.isEmpty())
        return false;

    QFileInfo info(imagePath);
    if (!info.exists())
        return false;

    QString configPath = info.dir().filePath("boardConfig.myconfig");
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        return false;
    }

    const QString content = QString::fromUtf8(file.readAll());
    file.close();

    // Parse <NeedDrawBoardLine>true|false</NeedDrawBoardLine>
    static const QRegularExpression drawRe(
        R"(<NeedDrawBoardLine>\s*(true|false)\s*</NeedDrawBoardLine>)",
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch drawMatch = drawRe.match(content);
    if (drawMatch.hasMatch())
    {
        hasNeedDrawFlag = true;
        needDrawLine = (drawMatch.captured(1).compare("true", Qt::CaseInsensitive) == 0);
    }

    // Parse <BoardLineColorString>R G B</BoardLineColorString>
    static const QRegularExpression colorRe(
        R"(<BoardLineColorString>\s*(\d+)\s+(\d+)\s+(\d+)\s*</BoardLineColorString>)");
    const QRegularExpressionMatch colorMatch = colorRe.match(content);
    if (colorMatch.hasMatch())
    {
        hasLineColor = true;
        lineColor = QColor(std::clamp(colorMatch.captured(1).toInt(), 0, 255),
                           std::clamp(colorMatch.captured(2).toInt(), 0, 255),
                           std::clamp(colorMatch.captured(3).toInt(), 0, 255));
    }

    return hasNeedDrawFlag || hasLineColor;
}

BoardGridInfo BoardGridDetector::computeDefaultLayout(const QImage& image, const QColor& lineColor)
{
    BoardGridInfo info;
    info.hasGrid = false;
    info.needsDrawGrid = true;
    info.confidence = 0.0;

    if (image.isNull())
        return info;

    const QImage argb = image.convertToFormat(QImage::Format_ARGB32);
    const QRect content = findOpaqueContentRect(argb);

    // Choose margins inside content area: ~10% horizontally, ~8.5% vertically
    const double padX = content.width() * 0.10;
    const double padY = content.height() * 0.085;

    const double availW = std::max(16.0, content.width() - 2.0 * padX);
    const double availH = std::max(18.0, content.height() - 2.0 * padY);

    // Prefer square cells centered nicely inside the available area
    const double cell = std::min(availW / kColIntervals, availH / kRowIntervals);
    const double gridW = cell * kColIntervals;
    const double gridH = cell * kRowIntervals;

    info.leftMargin = content.left() + (content.width() - gridW) * 0.5;
    info.topMargin = content.top() + (content.height() - gridH) * 0.5;
    info.cellWidth = cell;
    info.cellHeight = cell;
    info.gridRect = QRectF(info.leftMargin, info.topMargin, gridW, gridH);
    info.recommendedPieceSize = static_cast<int>(std::round(cell * 0.88));
    info.lineColor = lineColor.isValid() ? lineColor : pickContrastLineColor(argb, content);

    return info;
}

BoardGridInfo BoardGridDetector::detect(const QPixmap& pixmap, const QString& imagePath)
{
    if (pixmap.isNull())
    {
        return BoardGridInfo();
    }
    return detect(pixmap.toImage(), imagePath);
}

BoardGridInfo BoardGridDetector::detect(const QImage& image, const QString& imagePath)
{
    if (image.isNull())
    {
        return BoardGridInfo();
    }

    const QImage argb = image.convertToFormat(QImage::Format_ARGB32);
    const QRect fullContent = findOpaqueContentRect(argb);

    // 1. Check optional boardConfig.myconfig next to the image
    bool cfgHasDrawFlag = false;
    bool cfgNeedDrawLine = true;
    bool cfgHasColor = false;
    QColor cfgLineColor;
    tryLoadBoardConfig(imagePath, cfgHasDrawFlag, cfgNeedDrawLine, cfgHasColor, cfgLineColor);

    if (cfgHasDrawFlag && cfgNeedDrawLine)
    {
        BoardGridInfo def = computeDefaultLayout(argb, cfgHasColor ? cfgLineColor : QColor());
        qDebug()
            << "[BoardGridDetector] Config specifies NeedDrawBoardLine=true -> using default layout"
            << "rect:" << def.gridRect;
        return def;
    }

    // 2. Work at a normalized resolution for speed and noise suppression (wood grain / texture)
    constexpr int kTargetWidth = 480;
    const double scale =
        (argb.width() > kTargetWidth) ? static_cast<double>(kTargetWidth) / argb.width() : 1.0;

    const QImage workImg =
        (scale < 1.0)
            ? argb.scaled(std::max(1, static_cast<int>(std::round(argb.width() * scale))),
                          std::max(1, static_cast<int>(std::round(argb.height() * scale))),
                          Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            : argb;

    const int w = workImg.width();
    const int h = workImg.height();
    const QRect workContent(
        static_cast<int>(std::floor(fullContent.left() * scale)),
        static_cast<int>(std::floor(fullContent.top() * scale)),
        std::max(10, static_cast<int>(std::round(fullContent.width() * scale))),
        std::max(10, static_cast<int>(std::round(fullContent.height() * scale))));

    const std::vector<double> gray = imageToGray(workImg);
    std::vector<double> projX, projY;
    buildRidgeProfiles(gray, w, h, workContent, projX, projY);

    const int hpWinX = std::clamp(workContent.width() / 22, 6, 18);
    const int hpWinY = std::clamp(workContent.height() / 24, 6, 18);
    const std::vector<double> hpX = highPassProfile(projX, hpWinX);
    const std::vector<double> hpY = highPassProfile(projY, hpWinY);

    // Search for 9 vertical lines (8 intervals) and 10 horizontal lines (9 intervals)
    const auto candX =
        searchCombs(hpX, projX, kCols, workContent.left(), workContent.right(), 0.55, 0.96);
    const auto candY =
        searchCombs(hpY, projY, kRows, workContent.top(), workContent.bottom(), 0.55, 0.96);

    if (candX.empty() || candY.empty())
    {
        return computeDefaultLayout(argb, cfgHasColor ? cfgLineColor : QColor());
    }

    // Jointly pick the best (X, Y) pair preferring realistic cell aspect ratios (cellH / cellW in
    // [0.75, 1.35])
    Candidate1D bestX = candX.front();
    Candidate1D bestY = candY.front();
    double bestJointScore = -1e9;

    for (const auto& cx : candX)
    {
        for (const auto& cy : candY)
        {
            const double aspect = cy.step / std::max(1.0, cx.step);
            if (aspect < 0.72 || aspect > 1.38)
                continue;

            // Gentle preference for square cells (aspect ~ 1.0)
            const double aspectPenalty = 1.0 - std::min(0.35, std::abs(aspect - 1.0) * 0.6);
            const double joint = (cx.score + cy.score) * aspectPenalty;
            if (joint > bestJointScore)
            {
                bestJointScore = joint;
                bestX = cx;
                bestY = cy;
            }
        }
    }

    // Compute strict presence metrics to decide hasGrid vs needsDrawGrid
    const double xMed = medianValue(projX);
    const double yMed = medianValue(projY);
    const double xContrast = bestX.lineMean - bestX.midMean;
    const double yContrast = bestY.lineMean - bestY.midMean;
    const double xRelContrast = xContrast / std::max(1.0, xMed);
    const double yRelContrast = yContrast / std::max(1.0, yMed);

    const bool verticalLinesPresent =
        (bestX.peakRatio >= 0.75) && (xContrast >= 2.2) && (xRelContrast >= 0.25);
    const bool horizontalLinesPresent =
        (bestY.peakRatio >= 0.75) && (yContrast >= 2.2) && (yRelContrast >= 0.25);
    const bool bothStrong = verticalLinesPresent && horizontalLinesPresent;

    const double conf =
        std::clamp(0.5 * (bestX.peakRatio + bestY.peakRatio) *
                       std::clamp(std::min(xRelContrast, yRelContrast) / 0.8, 0.0, 1.0),
                   0.0, 1.0);

    qDebug() << "[BoardGridDetector] Analysis:"
             << "X(origin=" << bestX.origin / scale << "step=" << bestX.step / scale
             << "strong=" << bestX.strongCount << "/9"
             << "contrast=" << xContrast << "rel=" << xRelContrast << ")"
             << "Y(origin=" << bestY.origin / scale << "step=" << bestY.step / scale
             << "strong=" << bestY.strongCount << "/10"
             << "contrast=" << yContrast << "rel=" << yRelContrast << ")"
             << "hasGrid=" << bothStrong << "conf=" << conf;

    if (!bothStrong)
    {
        BoardGridInfo def = computeDefaultLayout(argb, cfgHasColor ? cfgLineColor : QColor());
        def.confidence = conf;
        return def;
    }

    // 3. Map coarse grid coordinates back to full image resolution and refine with linear fit
    double left = bestX.origin / scale;
    double top = bestY.origin / scale;
    double cellW = bestX.step / scale;
    double cellH = bestY.step / scale;

    if (scale < 1.0)
    {
        const std::vector<double> fullGray = imageToGray(argb);
        std::vector<double> fullProjX, fullProjY;
        buildRidgeProfiles(fullGray, argb.width(), argb.height(), fullContent, fullProjX,
                           fullProjY);
        const int r = std::clamp(static_cast<int>(std::round(1.0 / scale)) + 3, 4, 8);
        refineLinearFit(fullProjX, kCols, left, cellW, r);
        refineLinearFit(fullProjY, kRows, top, cellH, r);
    }
    else
    {
        refineLinearFit(projX, kCols, left, cellW, 4);
        refineLinearFit(projY, kRows, top, cellH, 4);
    }

    BoardGridInfo info;
    info.hasGrid = true;
    info.needsDrawGrid = false;
    info.leftMargin = left;
    info.topMargin = top;
    info.cellWidth = cellW;
    info.cellHeight = cellH;
    info.gridRect = QRectF(left, top, cellW * kColIntervals, cellH * kRowIntervals);
    info.recommendedPieceSize = static_cast<int>(std::round(std::min(cellW, cellH) * 0.88));
    info.confidence = conf;
    info.lineColor = cfgHasColor ? cfgLineColor : pickContrastLineColor(argb, fullContent);
    return info;
}

void BoardGridDetector::drawCrossMarker(QPainter& painter, const QPointF& center, double gap,
                                        double len, bool drawLeft, bool drawRight)
{
    const double cx = center.x();
    const double cy = center.y();

    // Upper-left & Lower-left L-brackets
    if (drawLeft)
    {
        painter.drawLine(QPointF(cx - gap, cy - gap), QPointF(cx - gap - len, cy - gap));
        painter.drawLine(QPointF(cx - gap, cy - gap), QPointF(cx - gap, cy - gap - len));

        painter.drawLine(QPointF(cx - gap, cy + gap), QPointF(cx - gap - len, cy + gap));
        painter.drawLine(QPointF(cx - gap, cy + gap), QPointF(cx - gap, cy + gap + len));
    }

    // Upper-right & Lower-right L-brackets
    if (drawRight)
    {
        painter.drawLine(QPointF(cx + gap, cy - gap), QPointF(cx + gap + len, cy - gap));
        painter.drawLine(QPointF(cx + gap, cy - gap), QPointF(cx + gap, cy - gap - len));

        painter.drawLine(QPointF(cx + gap, cy + gap), QPointF(cx + gap + len, cy + gap));
        painter.drawLine(QPointF(cx + gap, cy + gap), QPointF(cx + gap, cy + gap + len));
    }
}

void BoardGridDetector::drawGrid(QPainter& painter, const BoardGridInfo& grid)
{
    if (!grid.isValid())
        return;

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const double minCell = std::min(grid.cellWidth, grid.cellHeight);
    const double basePenW = std::clamp(minCell * 0.025, 1.0, 2.2);
    const double framePenW = basePenW * 1.9;
    const double frameGap = std::clamp(minCell * 0.09, 3.0, 7.0);

    const QColor col = grid.lineColor.isValid() ? grid.lineColor : Qt::black;

    // 1. Outer decorative border frame
    QPen framePen(col, framePenW, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
    painter.setPen(framePen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRect(grid.gridRect.adjusted(-frameGap, -frameGap, frameGap, frameGap));

    // 2. Inner grid lines
    QPen linePen(col, basePenW, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin);
    painter.setPen(linePen);

    const double x0 = grid.leftMargin;
    const double y0 = grid.topMargin;
    const double x8 = x0 + kColIntervals * grid.cellWidth;
    const double y4 = y0 + 4 * grid.cellHeight;
    const double y5 = y0 + 5 * grid.cellHeight;
    const double y9 = y0 + kRowIntervals * grid.cellHeight;

    // 10 horizontal lines (rows 0..9)
    for (int r = 0; r < kRows; ++r)
    {
        const double y = y0 + r * grid.cellHeight;
        painter.drawLine(QPointF(x0, y), QPointF(x8, y));
    }

    // 9 vertical lines (cols 0..8): outer borders continuous, inner lines break at river (rows 4-5)
    for (int c = 0; c < kCols; ++c)
    {
        const double x = x0 + c * grid.cellWidth;
        if (c == 0 || c == kCols - 1)
        {
            painter.drawLine(QPointF(x, y0), QPointF(x, y9));
        }
        else
        {
            painter.drawLine(QPointF(x, y0), QPointF(x, y4));
            painter.drawLine(QPointF(x, y5), QPointF(x, y9));
        }
    }

    // 3. Palace diagonals (top: rows 0-2, cols 3-5; bottom: rows 7-9, cols 3-5)
    painter.drawLine(grid.cellCenter(0, 3), grid.cellCenter(2, 5));
    painter.drawLine(grid.cellCenter(0, 5), grid.cellCenter(2, 3));
    painter.drawLine(grid.cellCenter(7, 3), grid.cellCenter(9, 5));
    painter.drawLine(grid.cellCenter(7, 5), grid.cellCenter(9, 3));

    // 4. Cannon and Pawn cross markers
    const double gap = std::clamp(minCell * 0.08, 2.5, 5.5);
    const double len = std::clamp(minCell * 0.20, 6.0, 14.0);

    // Cannons
    drawCrossMarker(painter, grid.cellCenter(2, 1), gap, len, true, true);
    drawCrossMarker(painter, grid.cellCenter(2, 7), gap, len, true, true);
    drawCrossMarker(painter, grid.cellCenter(7, 1), gap, len, true, true);
    drawCrossMarker(painter, grid.cellCenter(7, 7), gap, len, true, true);

    // Pawns (rows 3 and 6)
    for (int row : {3, 6})
    {
        for (int c = 0; c < kCols; c += 2)
        {
            const bool drawLeft = (c > 0);
            const bool drawRight = (c < kCols - 1);
            drawCrossMarker(painter, grid.cellCenter(row, c), gap, len, drawLeft, drawRight);
        }
    }

    painter.restore();
}
