#include <QTest>

#include <cmath>
#include <limits>

#include "VideoEffects.h"

namespace {

QImage testCard() {
  QImage img(64, 48, QImage::Format_RGB32);
  for (int y = 0; y < img.height(); ++y) {
    QRgb* row = reinterpret_cast<QRgb*>(img.scanLine(y));
    for (int x = 0; x < img.width(); ++x) {
      row[x] = qRgb((x * 4) % 256, (y * 5) % 256, ((x + y) * 3) % 256);
    }
  }
  return img;
}

bool imagesEqual(const QImage& a, const QImage& b) {
  if (a.size() != b.size() || a.format() != b.format()) {
    return false;
  }
  for (int y = 0; y < a.height(); ++y) {
    if (std::memcmp(a.constScanLine(y), b.constScanLine(y),
                    static_cast<size_t>(a.bytesPerLine())) != 0) {
      return false;
    }
  }
  return true;
}

}  // namespace

class TestEffects : public QObject {
  Q_OBJECT
 private slots:
  void catalogMatchesLibrary() {
    const QStringList effects = VideoEffects::availableEffects();
    QVERIFY(effects.contains("Blur"));
    QVERIFY(effects.contains("Color Correction"));
    QVERIFY(effects.contains("Sharpen"));
    QVERIFY(effects.contains("Vignette"));
    QVERIFY(effects.contains("Glitch"));
    QVERIFY(effects.contains("Sepia"));
    QVERIFY(effects.contains("Grayscale"));
    QVERIFY(effects.contains("Invert"));
    QVERIFY(effects.contains("Film Grain"));
    QVERIFY(effects.contains("Flicker"));
    QVERIFY(VideoEffects::isKnownEffect("Blur"));
    QVERIFY(!VideoEffects::isKnownEffect("Nonexistent"));
    QVERIFY(!VideoEffects::isKnownEffect(""));
  }

  void passthroughCases() {
    const QImage src = testCard();
    QVERIFY(imagesEqual(VideoEffects::apply(src, ""), src));
    QVERIFY(imagesEqual(VideoEffects::apply(src, "Nonexistent"), src));
    QVERIFY(VideoEffects::apply(QImage(), "Blur").isNull());
  }

  void eachEffectKeepsSizeAndChangesPixels() {
    const QImage src = testCard();
    for (const QString& name : VideoEffects::availableEffects()) {
      const QImage out = VideoEffects::apply(src, name);
      QCOMPARE(out.size(), src.size());
      QCOMPARE(out.format(), QImage::Format_RGB32);
      QVERIFY2(!imagesEqual(out, src), qPrintable(name));
    }
  }

  void tinyImagesDoNotCrash() {
    const QImage tiny(2, 2, QImage::Format_RGB32);
    for (const QString& name : VideoEffects::availableEffects()) {
      const QImage out = VideoEffects::apply(tiny, name);
      QCOMPARE(out.size(), tiny.size());
    }
  }

  void vignetteDarkensCorners() {
    QImage white(40, 40, QImage::Format_RGB32);
    white.fill(Qt::white);
    const QImage out = VideoEffects::apply(white, "Vignette");
    const int center = qRed(reinterpret_cast<const QRgb*>(out.constScanLine(20))[20]);
    const int corner = qRed(reinterpret_cast<const QRgb*>(out.constScanLine(0))[0]);
    QVERIFY(center > 200);
    QVERIFY(corner < center);
  }

  void clampParamsEnforcesSpecRanges() {
    // Way out of range clamps to spec max, not UB via int casts.
    const QVariantMap blurParams = VideoEffects::clampParams(
        QStringLiteral("Blur"), QVariantMap{{QStringLiteral("radius"), 1e9}});
    QCOMPARE(blurParams.value(QStringLiteral("radius")).toDouble(), 5.0);
    // Non-finite input falls back to the spec default.
    const QVariantMap cc = VideoEffects::clampParams(
        QStringLiteral("Color Correction"),
        QVariantMap{{QStringLiteral("contrast"), std::numeric_limits<double>::infinity()}});
    QCOMPARE(cc.value(QStringLiteral("contrast")).toDouble(), 1.2);
    // Unknown parameters pass through untouched.
    const QVariantMap unknown = VideoEffects::clampParams(
        QStringLiteral("Blur"), QVariantMap{{QStringLiteral("mystery"), 123.0}});
    QCOMPARE(unknown.value(QStringLiteral("mystery")).toDouble(), 123.0);
    // apply() must not crash or produce garbage on insane params.
    const QImage out = VideoEffects::apply(testCard(), QStringLiteral("Blur"),
                                           QVariantMap{{QStringLiteral("radius"), 1e9}});
    QCOMPARE(out.size(), testCard().size());
  }

  void animatedEffectsAdvanceWithTime() {
    const QImage src = testCard();
    for (const QString& name : {QStringLiteral("Glitch"), QStringLiteral("Film Grain"),
                                QStringLiteral("Flicker")}) {
      const QImage t0 = VideoEffects::apply(src, name, {}, 0.0);
      const QImage t1 = VideoEffects::apply(src, name, {}, 0.3);
      QCOMPARE(t0.size(), src.size());
      QCOMPARE(t1.size(), src.size());
      QVERIFY2(!imagesEqual(t0, t1), qPrintable(name + QStringLiteral(" is static over time")));
    }
  }

  void partialIntensityGrayscaleIsNotRedBiased() {
    QImage img(1, 1, QImage::Format_RGB32);
    img.setPixel(0, 0, qRgb(200, 100, 40));
    const QImage out = VideoEffects::apply(
        img, QStringLiteral("Grayscale"), QVariantMap{{QStringLiteral("intensity"), 0.5}});
    const QRgb px = out.pixel(0, 0);
    // Blend each channel toward luma independently; channels must differ.
    QVERIFY(qRed(px) != qGreen(px));
    QVERIFY(qGreen(px) != qBlue(px));
  }

  void effectTypeMappingIsStable() {
    QCOMPARE(VideoEffects::effectType(QString()), 0);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Nonexistent")), 0);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Blur")), 1);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Color Correction")), 2);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Sharpen")), 3);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Vignette")), 4);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Glitch")), 5);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Sepia")), 6);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Grayscale")), 7);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Invert")), 8);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Film Grain")), 9);
    QCOMPARE(VideoEffects::effectType(QStringLiteral("Flicker")), 10);
  }
};

QTEST_MAIN(TestEffects)
#include "TestEffects.moc"
