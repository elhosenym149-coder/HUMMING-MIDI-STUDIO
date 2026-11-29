#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace hms::experimental::umem {

struct ExtensionValue;
using ExtensionArray = std::vector<ExtensionValue>;
using ExtensionObject = std::map<std::string, std::shared_ptr<ExtensionValue>>;

// JSON-library-neutral value tree for provenance parameters and explicit extensions.
struct ExtensionValue {
    using Storage = std::variant<std::monostate, bool, std::int64_t, std::uint64_t,
                                 double, std::string, ExtensionArray, ExtensionObject>;
    Storage value;
};

using TimestampNs = std::int64_t;
using SampleIndex = std::uint64_t;

struct Confidence {
    std::string kind;
    double value{};
    std::string scale;
    std::string method;
    std::string method_version;
    bool calibrated_probability{};
};

struct Source {
    std::string id;
    std::string type;
    std::optional<std::uint64_t> sample_rate_hz;
    std::optional<std::uint64_t> channels;
    std::optional<TimestampNs> duration_ns;
    std::optional<std::string> content_sha256;
    std::optional<std::string> access_policy;
};

struct SourceSpan {
    std::string source_id;
    SampleIndex start_sample{};
    SampleIndex end_sample{};
    std::uint64_t sample_rate_hz{};
};

struct PitchPoint {
    TimestampNs time_ns{};
    double pitch_cents_a4{};
    std::optional<double> frequency_hz;
    std::optional<Confidence> confidence;
};

struct PitchCurve {
    std::string interpolation{"linear"};
    std::vector<PitchPoint> points;
};

struct ExpressionPoint {
    TimestampNs time_ns{};
    double value{};
};

struct ExpressionCurve {
    std::string parameter;
    std::string unit;
    std::string interpolation{"linear"};
    std::vector<ExpressionPoint> points;
};

struct NoteEvent {
    std::string id;
    std::string origin;
    TimestampNs start_ns{};
    TimestampNs end_ns{};
    double pitch_cents_a4{};
    std::optional<double> frequency_hz;
    std::optional<int> midi_key_hint;
    std::optional<int> velocity;
    std::optional<Confidence> confidence;
    std::vector<SourceSpan> source_refs;
    std::optional<PitchCurve> pitch_curve;
    std::vector<ExpressionCurve> expression_curves;
    std::vector<std::string> provenance_refs;
};

struct Track {
    std::string id;
    std::optional<std::string> name;
    std::string role;
    std::vector<NoteEvent> events;
};

struct Provenance {
    std::string id;
    std::string method;
    std::string method_version;
    ExtensionObject parameters;
    std::vector<std::string> input_refs;
};

struct TempoPoint {
    TimestampNs time_ns{};
    double bpm{};
};

struct Interpretation {
    std::optional<std::string> maqam_id;
    std::optional<double> tonic_cents_a4;
    std::optional<std::string> tuning_profile_id;
    std::optional<std::string> policy;
};

struct Document {
    std::string schema_version{"0.2-draft"};
    std::string document_id;
    std::string timebase_kind{"integer"};
    std::string timebase_unit{"nanoseconds"};
    std::string timebase_origin{"source_audio_start"};
    std::vector<Source> sources;
    std::vector<Track> tracks;
    std::vector<TempoPoint> tempo_map;
    std::optional<Interpretation> interpretation;
    std::vector<Provenance> provenance;
    ExtensionObject extensions;
};

enum class DiagnosticCode {
    InvalidEnvelope,
    DuplicateId,
    AmbiguousSourceProvenanceId,
    EmptyTracks,
    InvalidSource,
    InvalidProvenance,
    ProvenanceCycle,
    InvalidEvent,
    InvalidConfidence,
    InvalidSourceSpan,
    InvalidCurve,
    InvalidTempo,
    InvalidInterpretation,
    InvalidExtension
};

struct Diagnostic {
    DiagnosticCode code{};
    std::string path;
    std::string message;
};

struct ValidationResult {
    std::vector<Diagnostic> diagnostics;
    bool ok() const noexcept { return diagnostics.empty(); }
};

// Experimental in-memory validator only. It is not the production UMEM contract.
ValidationResult validate(const Document& document);

} // namespace hms::experimental::umem
