#include "VideoEffects.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {

inline int clamp8(int v) {
  return v < 0 ? 0 : (v > 255 ? 255 : v);
}

QImage boxBlurOnce(const QImage& src) {
  const int w = src.width();
  const int h = src.height();
  QImage dst(w, h, QImage::Format_RGB32);
  for (int y = 0; y < h; ++y) {
    const int y0 = std::max(0, y - 1);
    const int y1 = std::min(h - 1, y + 1);
    const QRgb* r0 = reinterpret_cast<const QRgb*>(src.constScanLine(y0));
    const QRgb* r1 = reinterpret_cast<const QRgb*>(src.constScanLine(y));
    const QRgb* r2 = reinterpret_cast<const QRgb*>(src.constScanLine(y1));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < w; ++x) {
      const int x0 = std::max(0, x - 1);
      const int x1 = std::min(w - 1, x + 1);
      int r = 0, g = 0, b = 0;
      r += qRed(r0[x0]) + qRed(r0[x]) + qRed(r0[x1]);
      r += qRed(r1[x0]) + qRed(r1[x]) + qRed(r1[x1]);
      r += qRed(r2[x0]) + qRed(r2[x]) + qRed(r2[x1]);
      g += qGreen(r0[x0]) + qGreen(r0[x]) + qGreen(r0[x1]);
      g += qGreen(r1[x0]) + qGreen(r1[x]) + qGreen(r1[x1]);
      g += qGreen(r2[x0]) + qGreen(r2[x]) + qGreen(r2[x1]);
      b += qBlue(r0[x0]) + qBlue(r0[x]) + qBlue(r0[x1]);
      b += qBlue(r1[x0]) + qBlue(r1[x]) + qBlue(r1[x1]);
      b += qBlue(r2[x0]) + qBlue(r2[x]) + qBlue(r2[x1]);
      out[x] = qRgb(r / 9, g / 9, b / 9);
    }
  }
  return dst;
}

}  // namespace

QStringList VideoEffects::availableEffects() {
  // Static cache: previously rebuilt (with QString allocations) on every
  // isKnownEffect() call in the per-frame monitor/export paths.
  static const QStringList effects = {
      QStringLiteral("Blur"),      QStringLiteral("Color Correction"),
      QStringLiteral("Sharpen"),   QStringLiteral("Vignette"),
      QStringLiteral("Glitch"),    QStringLiteral("Sepia"),
      QStringLiteral("Grayscale"), QStringLiteral("Invert"),
      QStringLiteral("Film Grain"), QStringLiteral("Flicker")};
  return effects;
}

int VideoEffects::effectType(const QString& name) {
  // Keep in sync with the effectType branches in shaders/videoeffect.frag.
  if (name == QLatin1String("Blur")) return 1;
  if (name == QLatin1String("Color Correction")) return 2;
  if (name == QLatin1String("Sharpen")) return 3;
  if (name == QLatin1String("Vignette")) return 4;
  if (name == QLatin1String("Glitch")) return 5;
  if (name == QLatin1String("Sepia")) return 6;
  if (name == QLatin1String("Grayscale")) return 7;
  if (name == QLatin1String("Invert")) return 8;
  if (name == QLatin1String("Film Grain")) return 9;
  if (name == QLatin1String("Flicker")) return 10;
  return 0;
}

bool VideoEffects::isKnownEffect(const QString& name) {
  return availableEffects().contains(name);
}

double VideoEffects::param(const QVariantMap& params, const QString& key, double def) {
  const QVariant v = params.value(key);
  if (!v.isValid()) {
    return def;
  }
  const double d = v.toDouble();
  return std::isfinite(d) != 0 ? d : def;
}

QImage VideoEffects::toRgb32(const QImage& frame) {
  if (frame.format() == QImage::Format_RGB32 || frame.format() == QImage::Format_ARGB32) {
    return frame;
  }
  return frame.convertToFormat(QImage::Format_RGB32);
}

QVariantMap VideoEffects::clampParams(const QString& effectName, const QVariantMap& params) {
  const QVector<EffectParamSpec> specs = effectParamSpecs(effectName);
  if (specs.isEmpty()) {
    return params;
  }
  QVariantMap out = params;
  for (const EffectParamSpec& spec : specs) {
    const QVariant v = out.value(spec.name);
    if (!v.isValid()) {
      continue;  // missing keys fall back to defaults at read time
    }
    double d = v.toDouble();
    if (!std::isfinite(d)) {
      d = spec.def;
    }
    d = std::clamp(d, spec.min, spec.max);
    out.insert(spec.name, d);
  }
  return out;
}

QImage VideoEffects::apply(const QImage& frame,
                           const QString& effectName,
                           const QVariantMap& params,
                           double timeSeconds) {
  if (frame.isNull() || effectName.isEmpty()) {
    return frame;
  }
  const QImage src = toRgb32(frame);
  const QVariantMap p = clampParams(effectName, params);
  const double t = std::isfinite(timeSeconds) ? std::max(0.0, timeSeconds) : 0.0;
  if (effectName == QLatin1String("Blur")) {
    return blur(src, p);
  }
  if (effectName == QLatin1String("Color Correction")) {
    return colorCorrect(src, p);
  }
  if (effectName == QLatin1String("Sharpen")) {
    return sharpen(src, p);
  }
  if (effectName == QLatin1String("Vignette")) {
    return vignette(src, p);
  }
  if (effectName == QLatin1String("Glitch")) {
    return glitch(src, p, t);
  }
  if (effectName == QLatin1String("Sepia")) {
    return sepia(src, p);
  }
  if (effectName == QLatin1String("Grayscale")) {
    return grayscale(src, p);
  }
  if (effectName == QLatin1String("Invert")) {
    return invert(src, p);
  }
  if (effectName == QLatin1String("Film Grain")) {
    return filmGrain(src, p, t);
  }
  if (effectName == QLatin1String("Flicker")) {
    return flicker(src, p, t);
  }
  return frame;
}

QVector<EffectParamSpec> VideoEffects::effectParamSpecs(const QString& effectName) {
  if (effectName == QLatin1String("Blur")) {
    return {EffectParamSpec{QStringLiteral("radius"), QStringLiteral("Blur radius"), 1.0, 5.0, 2.0,
                            1.0}};
  }
  if (effectName == QLatin1String("Color Correction")) {
    return {
        EffectParamSpec{QStringLiteral("contrast"), QStringLiteral("Contrast"), 0.5, 2.0, 1.2, 0.1},
        EffectParamSpec{QStringLiteral("saturation"), QStringLiteral("Saturation"), 0.0, 2.0, 1.3,
                        0.1},
    };
  }
  if (effectName == QLatin1String("Sharpen")) {
    return {EffectParamSpec{QStringLiteral("amount"), QStringLiteral("Sharpen amount"), 0.0, 2.0,
                            1.0, 0.1}};
  }
  if (effectName == QLatin1String("Vignette")) {
    return {
        EffectParamSpec{QStringLiteral("amount"), QStringLiteral("Vignette amount"), 0.0, 1.0, 0.55,
                        0.05},
        EffectParamSpec{QStringLiteral("midpoint"), QStringLiteral("Vignette midpoint"), 0.0, 1.0,
                        0.5, 0.05},
    };
  }
  if (effectName == QLatin1String("Glitch")) {
    return {EffectParamSpec{QStringLiteral("intensity"), QStringLiteral("Glitch intensity"), 0.0,
                            1.0, 0.5, 0.05}};
  }
  if (effectName == QLatin1String("Sepia")) {
    return {EffectParamSpec{QStringLiteral("intensity"), QStringLiteral("Sepia intensity"), 0.0,
                            1.0, 1.0, 0.05}};
  }
  if (effectName == QLatin1String("Grayscale")) {
    return {EffectParamSpec{QStringLiteral("intensity"), QStringLiteral("Grayscale intensity"), 0.0,
                            1.0, 1.0, 0.05}};
  }
  if (effectName == QLatin1String("Invert")) {
    return {EffectParamSpec{QStringLiteral("intensity"), QStringLiteral("Invert intensity"), 0.0,
                            1.0, 1.0, 0.05}};
  }
  if (effectName == QLatin1String("Film Grain")) {
    return {EffectParamSpec{QStringLiteral("amount"), QStringLiteral("Grain amount"), 0.0, 1.0, 0.3,
                            0.05}};
  }
  if (effectName == QLatin1String("Flicker")) {
    return {
        EffectParamSpec{QStringLiteral("amount"), QStringLiteral("Flicker amount"), 0.0, 1.0, 0.15,
                        0.05},
        EffectParamSpec{QStringLiteral("frequency"), QStringLiteral("Flicker rate (Hz)"), 0.5, 20.0,
                        8.0, 0.5},
    };
  }
  return {};
}

QImage VideoEffects::blur(const QImage& frame, const QVariantMap& params) {
  if (frame.width() < 3 || frame.height() < 3) {
    return frame;
  }
  const int passes =
      static_cast<int>(std::clamp(param(params, QStringLiteral("radius"), 2.0), 1.0, 5.0));
  // Fast path for large frames (4K preview / 1080p export): blur at half
  // resolution then upscale. ~4x fewer pixels through the 3x3 kernel;
  // visually indistinguishable for a blur.
  const qint64 pixels = static_cast<qint64>(frame.width()) * frame.height();
  QImage working = frame;
  if (pixels > 2000000) {
    working = frame.scaled(frame.width() / 2, frame.height() / 2, Qt::IgnoreAspectRatio,
                           Qt::SmoothTransformation);
  }
  QImage result = working;
  for (int i = 0; i < passes; ++i) {
    result = boxBlurOnce(result);
  }
  if (pixels > 2000000) {
    result = result.scaled(frame.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
  }
  return result;
}

QImage VideoEffects::colorCorrect(const QImage& frame, const QVariantMap& params) {
  const double contrast = param(params, QStringLiteral("contrast"), 1.2);
  const double saturation = param(params, QStringLiteral("saturation"), 1.3);
  QImage dst(frame.size(), QImage::Format_RGB32);
  for (int y = 0; y < frame.height(); ++y) {
    const QRgb* src = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < frame.width(); ++x) {
      const int r0 = qRed(src[x]);
      const int g0 = qGreen(src[x]);
      const int b0 = qBlue(src[x]);
      const int luma = (r0 * 30 + g0 * 59 + b0 * 11) / 100;
      const double sr = ((r0 - 128) * contrast) + 128 + (r0 - luma) * saturation * 0.3;
      const double sg = ((g0 - 128) * contrast) + 128 + (g0 - luma) * saturation * 0.3;
      const double sb = ((b0 - 128) * contrast) + 128 + (b0 - luma) * saturation * 0.3;
      out[x] = qRgb(clamp8(static_cast<int>(sr)), clamp8(static_cast<int>(sg)),
                    clamp8(static_cast<int>(sb)));
    }
  }
  return dst;
}

QImage VideoEffects::sharpen(const QImage& frame, const QVariantMap& params) {
  if (frame.width() < 3 || frame.height() < 3) {
    return frame;
  }
  const double amount = param(params, QStringLiteral("amount"), 1.0);
  QImage dst(frame.size(), QImage::Format_RGB32);
  for (int y = 0; y < frame.height(); ++y) {
    const int y0 = std::max(0, y - 1);
    const int y1 = std::min(frame.height() - 1, y + 1);
    const QRgb* r0 = reinterpret_cast<const QRgb*>(frame.constScanLine(y0));
    const QRgb* r1 = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    const QRgb* r2 = reinterpret_cast<const QRgb*>(frame.constScanLine(y1));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < frame.width(); ++x) {
      const int x0 = std::max(0, x - 1);
      const int x1 = std::min(frame.width() - 1, x + 1);
      const int r = clamp8(
          static_cast<int>(qRed(r1[x]) + amount * (4 * qRed(r1[x]) - qRed(r0[x]) - qRed(r2[x]) -
                                                   qRed(r1[x0]) - qRed(r1[x1]))));
      const int g = clamp8(static_cast<int>(
          qGreen(r1[x]) + amount * (4 * qGreen(r1[x]) - qGreen(r0[x]) - qGreen(r2[x]) -
                                    qGreen(r1[x0]) - qGreen(r1[x1]))));
      const int b = clamp8(
          static_cast<int>(qBlue(r1[x]) + amount * (4 * qBlue(r1[x]) - qBlue(r0[x]) - qBlue(r2[x]) -
                                                    qBlue(r1[x0]) - qBlue(r1[x1]))));
      out[x] = qRgb(r, g, b);
    }
  }
  return dst;
}

QImage VideoEffects::vignette(const QImage& frame, const QVariantMap& params) {
  const int w = frame.width();
  const int h = frame.height();
  if (w <= 0 || h <= 0) {
    return frame;
  }
  const double amount = param(params, QStringLiteral("amount"), 0.55);
  const double midpoint = param(params, QStringLiteral("midpoint"), 0.5);
  const double cx = w / 2.0;
  const double cy = h / 2.0;
  const double invMax2 = 1.0 / std::max(1.0, cx * cx + cy * cy);
  // Precompute per-column dx^2 term; per-pixel work is then a multiply-add
  // (no sqrt).
  std::vector<double> colDx2(static_cast<size_t>(w));
  for (int x = 0; x < w; ++x) {
    const double dx = x - cx;
    colDx2[static_cast<size_t>(x)] = dx * dx * invMax2;
  }
  static const int kLutN = 256;
  int lut[kLutN + 1];
  for (int i = 0; i <= kLutN; ++i) {
    const double d2 = i / static_cast<double>(kLutN);
    // amount scales the darkening strength; midpoint shifts the falloff
    // center. factor = 1 - amount * (1 - midpoint * (1 - d2)) mapped to
    // [0.45, 1.0] floor.
    const double base = 1.0 - 0.75 * d2;
    const double adjusted = 1.0 - amount * (1.0 - base);
    lut[i] = static_cast<int>(
        std::lround(std::max(0.45, midpoint + (1.0 - midpoint) * adjusted) * 256.0));
  }
  QImage dst(frame.size(), QImage::Format_RGB32);
  for (int y = 0; y < h; ++y) {
    const double dy = y - cy;
    const double dy2 = dy * dy * invMax2;
    const QRgb* src = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < w; ++x) {
      double d2 = colDx2[static_cast<size_t>(x)] + dy2;
      if (d2 > 1.0) {
        d2 = 1.0;
      }
      const int f = lut[static_cast<int>(std::lround(d2 * kLutN))];
      out[x] = qRgb((qRed(src[x]) * f) >> 8, (qGreen(src[x]) * f) >> 8, (qBlue(src[x]) * f) >> 8);
    }
  }
  return dst;
}

// Cheap deterministic 32-bit hash (xorshift-style avalanche) used by the
// animated effects. Same inputs always produce the same output, which is
// what makes export deterministic and the CPU path match the GPU shader.
namespace {
quint32 hash32(quint32 v) {
  v ^= v >> 13;
  v *= 0x5bd1e995u;
  v ^= v >> 15;
  v *= 0x1b873593u;
  v ^= v >> 16;
  return v;
}
}  // namespace

QImage VideoEffects::glitch(const QImage& frame, const QVariantMap& params, double timeSeconds) {
  const double intensity = param(params, QStringLiteral("intensity"), 0.5);
  const int w = frame.width();
  const int h = frame.height();
  QImage dst(frame.size(), QImage::Format_RGB32);
  const int shiftMax = static_cast<int>(std::lround(intensity * 12.0));
  // Animation clock: effects tick at 4 Hz so the glitch pattern jumps in
  // discrete, beat-like steps instead of smearing every frame.
  const quint32 tick = static_cast<quint32>(std::floor(std::max(0.0, timeSeconds) * 4.0));
  for (int y = 0; y < h; ++y) {
    const QRgb* src = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    const int band = (y / 7) % 5;
    const quint32 bandHash = hash32(static_cast<quint32>(band) * 2654435761u + tick * 2246822519u);
    // Each 7-row band stays still most ticks, jumping +/- shiftMax otherwise.
    int shift = 0;
    if (bandHash % 100u < static_cast<quint32>(20.0 + intensity * 60.0)) {
      shift = (bandHash & 0x100u) ? shiftMax : -shiftMax;
    }
    // Tear rows: narrow 2-row glitches sprinkled pseudo-randomly per tick.
    const quint32 rowHash = hash32(static_cast<quint32>(y / 13) * 3266489917u ^ (tick + 7u));
    const bool tear = intensity > 0.0 && rowHash % 100u < static_cast<quint32>(intensity * 22.0);
    for (int x = 0; x < w; ++x) {
      const int xs = std::clamp(x + shift, 0, w - 1);
      const int xr = std::clamp(x + static_cast<int>(3.0 * intensity), 0, w - 1);
      const int xb = std::clamp(x - static_cast<int>(3.0 * intensity), 0, w - 1);
      int g = qGreen(src[xs]);
      if (tear) {
        g = 255 - g;
      }
      out[x] = qRgb(qRed(src[xr]), g, qBlue(src[xb]));
    }
  }
  return dst;
}

QImage VideoEffects::filmGrain(const QImage& frame, const QVariantMap& params, double timeSeconds) {
  const double amount = param(params, QStringLiteral("amount"), 0.3);
  const int w = frame.width();
  const int h = frame.height();
  QImage dst(frame.size(), QImage::Format_RGB32);
  // Quantize the animation clock to ~12 hops per second so the grain
  // crackles rather than interpolating.
  const quint32 tick = static_cast<quint32>(std::floor(std::max(0.0, timeSeconds) * 12.0));
  const int amp = static_cast<int>(std::lround(amount * 64.0));
  for (int y = 0; y < h; ++y) {
    const QRgb* src = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < w; ++x) {
      const quint32 n =
          hash32(static_cast<quint32>(x) * 374761393u + static_cast<quint32>(y) * 668265263u +
                 tick * 1442695041u);
      const int noise = static_cast<int>(n % (2u * static_cast<quint32>(amp) + 1u)) - amp;
      out[x] = qRgb(clamp8(qRed(src[x]) + noise), clamp8(qGreen(src[x]) + noise),
                    clamp8(qBlue(src[x]) + noise));
    }
  }
  return dst;
}

QImage VideoEffects::flicker(const QImage& frame, const QVariantMap& params, double timeSeconds) {
  const double amount = param(params, QStringLiteral("amount"), 0.15);
  const double frequency = param(params, QStringLiteral("frequency"), 8.0);
  const int w = frame.width();
  const int h = frame.height();
  QImage dst(frame.size(), QImage::Format_RGB32);
  // Phase-offset sine dips: 0.5+0.5*sin(...) is 0.5 at t=0 so the effect is
  // visible from the very first frame.
  const double phase =
      0.5 + 0.5 * std::sin(6.283185307179586 * frequency * std::max(0.0, timeSeconds) + 1.0);
  const double n = phase * phase * phase;  // sharpen the dips
  const int delta = static_cast<int>(std::lround(amount * n * 255.0));
  for (int y = 0; y < h; ++y) {
    const QRgb* src = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < w; ++x) {
      out[x] = qRgb(clamp8(qRed(src[x]) - delta), clamp8(qGreen(src[x]) - delta),
                    clamp8(qBlue(src[x]) - delta));
    }
  }
  return dst;
}

QImage VideoEffects::sepia(const QImage& frame, const QVariantMap& params) {
  const double intensity = param(params, QStringLiteral("intensity"), 1.0);
  const int w = frame.width();
  const int h = frame.height();
  QImage dst(frame.size(), QImage::Format_RGB32);
  for (int y = 0; y < h; ++y) {
    const QRgb* src = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < w; ++x) {
      const int r0 = qRed(src[x]);
      const int g0 = qGreen(src[x]);
      const int b0 = qBlue(src[x]);
      const int sr = clamp8(static_cast<int>(r0 * 0.393 + g0 * 0.769 + b0 * 0.189));
      const int sg = clamp8(static_cast<int>(r0 * 0.349 + g0 * 0.686 + b0 * 0.168));
      const int sb = clamp8(static_cast<int>(r0 * 0.272 + g0 * 0.534 + b0 * 0.131));
      out[x] = qRgb(clamp8(static_cast<int>(r0 + (sr - r0) * intensity)),
                    clamp8(static_cast<int>(g0 + (sg - g0) * intensity)),
                    clamp8(static_cast<int>(b0 + (sb - b0) * intensity)));
    }
  }
  return dst;
}

QImage VideoEffects::grayscale(const QImage& frame, const QVariantMap& params) {
  const double intensity = param(params, QStringLiteral("intensity"), 1.0);
  const int w = frame.width();
  const int h = frame.height();
  QImage dst(frame.size(), QImage::Format_RGB32);
  for (int y = 0; y < h; ++y) {
    const QRgb* src = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < w; ++x) {
      const int r0 = qRed(src[x]);
      const int g0 = qGreen(src[x]);
      const int b0 = qBlue(src[x]);
      const int luma = (r0 * 30 + g0 * 59 + b0 * 11) / 100;
      // Blend each channel toward luma (matches the Sepia/Invert intensity
      // model); the previous red-only computation tinted mid intensities.
      out[x] = qRgb(clamp8(static_cast<int>(r0 + (luma - r0) * intensity)),
                    clamp8(static_cast<int>(g0 + (luma - g0) * intensity)),
                    clamp8(static_cast<int>(b0 + (luma - b0) * intensity)));
    }
  }
  return dst;
}

QImage VideoEffects::invert(const QImage& frame, const QVariantMap& params) {
  const double intensity = param(params, QStringLiteral("intensity"), 1.0);
  const int w = frame.width();
  const int h = frame.height();
  QImage dst(frame.size(), QImage::Format_RGB32);
  for (int y = 0; y < h; ++y) {
    const QRgb* src = reinterpret_cast<const QRgb*>(frame.constScanLine(y));
    QRgb* out = reinterpret_cast<QRgb*>(dst.scanLine(y));
    for (int x = 0; x < w; ++x) {
      out[x] =
          qRgb(clamp8(static_cast<int>(qRed(src[x]) + (255 - 2 * qRed(src[x])) * intensity)),
               clamp8(static_cast<int>(qGreen(src[x]) + (255 - 2 * qGreen(src[x])) * intensity)),
               clamp8(static_cast<int>(qBlue(src[x]) + (255 - 2 * qBlue(src[x])) * intensity)));
    }
  }
  return dst;
}
