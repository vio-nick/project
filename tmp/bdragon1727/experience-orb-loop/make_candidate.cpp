#include <QColor>
#include <QImage>
#include <QPainter>
#include <QRect>
#include <QString>

#include <iostream>

int main()
{
    constexpr int cellSize = 64;
    constexpr int sourceRow = 2; // Cyan/blue variant.
    constexpr int keptFrames = 5;
    constexpr int previewScale = 4;
    constexpr int previewGap = 12;

    const QString source =
        QStringLiteral("../effect-and-fx-pixel-all/extracted/Free/Part 9/428.png");
    const QImage sheet(source);
    if (sheet.isNull()) {
        std::cerr << "Unable to read " << source.toStdString() << '\n';
        return 1;
    }

    QImage trimmed(cellSize * keptFrames, cellSize, QImage::Format_RGBA8888);
    trimmed.fill(Qt::transparent);
    QPainter trimmedPainter(&trimmed);
    for (int frame = 0; frame < keptFrames; ++frame) {
        const QRect sourceRect(frame * cellSize, sourceRow * cellSize, cellSize, cellSize);
        trimmedPainter.drawImage(frame * cellSize, 0, sheet, sourceRect.x(), sourceRect.y(),
                                 sourceRect.width(), sourceRect.height());
    }
    trimmedPainter.end();
    if (!trimmed.save(QStringLiteral("experience_orb_cyan_loop_5f.png"))) {
        std::cerr << "Unable to write trimmed spritesheet\n";
        return 1;
    }

    const int scaledCell = cellSize * previewScale;
    QImage contactSheet(keptFrames * scaledCell + (keptFrames - 1) * previewGap,
                        scaledCell, QImage::Format_RGB32);
    contactSheet.fill(QColor(24, 26, 32));
    QPainter previewPainter(&contactSheet);
    previewPainter.setRenderHint(QPainter::SmoothPixmapTransform, false);
    for (int frame = 0; frame < keptFrames; ++frame) {
        const QRect sourceRect(frame * cellSize, 0, cellSize, cellSize);
        const QRect targetRect(frame * (scaledCell + previewGap), 0, scaledCell, scaledCell);
        previewPainter.drawImage(targetRect, trimmed, sourceRect);
    }
    previewPainter.end();
    if (!contactSheet.save(QStringLiteral("experience_orb_cyan_frames_5f_4x.png"))) {
        std::cerr << "Unable to write contact sheet\n";
        return 1;
    }

    return 0;
}
