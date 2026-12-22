#include "core/ExpressionExtractor.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace hms::core {
namespace {
struct Point { std::int64_t sample; double cents; double confidence; };

void appendSpan(PerformanceTake& out, std::int64_t start, std::int64_t end,
                double strength, double confidence, ArticulationKind kind) {
    if (end <= start) return;
    PerformanceEvent e{};
    e.kind = EventKind::Articulation;
    e.origin = EventOrigin::Detected;
    e.samplePosition = start;
    e.durationSamples = static_cast<double>(end - start);
    e.value = strength;
    e.confidence = std::clamp(confidence, 0.0, 1.0);
    e.articulation = static_cast<std::uint16_t>(kind);
    out.append(e);
}
}

ExpressionAnalysisSummary ExpressionExtractor::analyze(
    const PerformanceTake& source, PerformanceTake& expressionTake,
    const ExpressionAnalysisConfig& cfg) {
    ExpressionAnalysisSummary summary{};
    if (!source.isValid() || !expressionTake.isValid() ||
        !std::isfinite(cfg.minimumConfidence) || cfg.minimumConfidence < 0.0 ||
        cfg.minimumConfidence > 1.0 || source.sampleRate < 8000.0) return summary;

    std::vector<Point> points;
    points.reserve(source.events.size());
    for (const auto& e : source.events) {
        if (e.kind != EventKind::Pitch || e.confidence < cfg.minimumConfidence) continue;
        points.push_back({e.samplePosition, e.pitchCents, e.confidence});
    }
    summary.pitchPoints = static_cast<std::uint32_t>(points.size());
    if (points.size() < 4) return summary;

    // Detrend by the endpoint line; a stable alternating residual indicates vibrato.
    const double totalSamples = static_cast<double>(points.back().sample - points.front().sample);
    if (totalSamples >= static_cast<double>(cfg.minimumSpanSamples)) {
        const double slope = (points.back().cents - points.front().cents) / totalSamples;
        std::vector<double> residuals;
        residuals.reserve(points.size());
        double mean = 0.0, confidence = 0.0;
        for (const auto& p : points) {
            const double trend = points.front().cents +
                slope * static_cast<double>(p.sample - points.front().sample);
            const double r = p.cents - trend;
            residuals.push_back(r);
            mean += r;
            confidence += p.confidence;
        }
        mean /= static_cast<double>(points.size());
        confidence /= static_cast<double>(points.size());
        double depth = 0.0;
        int crossings = 0;
        double previous = residuals.front() - mean;
        for (std::size_t i = 0; i < residuals.size(); ++i) {
            const double centered = residuals[i] - mean;
            depth = std::max(depth, std::abs(centered));
            if (i && ((centered >= 0.0 && previous < 0.0) ||
                      (centered < 0.0 && previous >= 0.0))) ++crossings;
            previous = centered;
        }
        const double durationSeconds = totalSamples / source.sampleRate;
        const double rate = durationSeconds > 0.0
            ? static_cast<double>(crossings) / (2.0 * durationSeconds) : 0.0;
        if (depth >= cfg.vibratoMinimumDepthCents &&
            depth <= cfg.vibratoMaximumDepthCents &&
            rate >= cfg.vibratoMinimumRateHz && rate <= cfg.vibratoMaximumRateHz) {
            appendSpan(expressionTake, points.front().sample, points.back().sample,
                       depth, confidence, ArticulationKind::Vibrato);
            ++summary.vibratoSpans;
        }
    }

    // Detect sustained directional movement and rapid alternating pitch motion.
    int glideRun = 0;
    std::size_t glideStart = 0;
    int trillChanges = 0;
    int trillDirection = 0;
    std::size_t trillStart = 0;
    for (std::size_t i = 1; i < points.size(); ++i) {
        const auto ds = points[i].sample - points[i - 1].sample;
        if (ds <= 0) continue;
        const double dt = static_cast<double>(ds) / source.sampleRate;
        const double delta = points[i].cents - points[i - 1].cents;
        const double rate = std::abs(delta) / dt;
        const int direction = (delta > 8.0) ? 1 : ((delta < -8.0) ? -1 : 0);

        if (rate >= cfg.glideMinimumRateCentsPerSecond && direction != 0) {
            if (glideRun == 0) glideStart = i - 1;
            ++glideRun;
        } else if (glideRun >= 2) {
            const double span = std::abs(points[i - 1].cents - points[glideStart].cents);
            appendSpan(expressionTake, points[glideStart].sample, points[i - 1].sample,
                       span, (points[glideStart].confidence + points[i - 1].confidence) * 0.5,
                       ArticulationKind::Glide);
            ++summary.glideSpans;
            glideRun = 0;
        } else {
            glideRun = 0;
        }

        if (direction != 0 && trillDirection != 0 && direction != trillDirection) {
            if (trillChanges == 0) trillStart = i - 1;
            ++trillChanges;
        } else if (direction == 0) {
            trillChanges = 0;
        }
        if (direction != 0) trillDirection = direction;
        if (trillChanges >= 4) {
            const double spanSeconds = static_cast<double>(
                points[i].sample - points[trillStart].sample) / source.sampleRate;
            const double rateHz = spanSeconds > 0.0
                ? static_cast<double>(trillChanges) / (2.0 * spanSeconds) : 0.0;
            if (rateHz >= cfg.trillMinimumRateHz) {
                appendSpan(expressionTake, points[trillStart].sample, points[i].sample,
                           rateHz, (points[trillStart].confidence + points[i].confidence) * 0.5,
                           ArticulationKind::Trill);
                ++summary.trillSpans;
            }
            trillChanges = 0;
        }
    }
    if (glideRun >= 2) {
        const auto last = points.size() - 1;
        appendSpan(expressionTake, points[glideStart].sample, points[last].sample,
                   std::abs(points[last].cents - points[glideStart].cents),
                   (points[glideStart].confidence + points[last].confidence) * 0.5,
                   ArticulationKind::Glide);
        ++summary.glideSpans;
    }
    expressionTake.sampleRate = source.sampleRate;
    expressionTake.source = "HMS ExpressionExtractor";
    expressionTake.normalize();
    return summary;
}

} // namespace hms::core
