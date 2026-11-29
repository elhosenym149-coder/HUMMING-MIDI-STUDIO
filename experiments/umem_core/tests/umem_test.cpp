#include "hms/experimental/umem.hpp"

#include <cstdlib>
#include <cstdint>
#include <limits>
#include <memory>
#include <iostream>
#include <string>
#include <utility>
#include <variant>

using namespace hms::experimental::umem;

static Document valid_document() {
    Document d;
    d.document_id = "example-humming-document";
    d.sources.push_back({"audio-001", "audio", 44100, 1, 1'000'000'000,
                         std::string(64, 'a'), std::string("synthetic")});
    d.provenance.push_back({"analysis-001", "experimental-yin", "0.1",
                            {{"frame_size_samples", std::make_shared<ExtensionValue>(ExtensionValue{std::int64_t{2048}})}}, {"audio-001"}});
    NoteEvent note;
    note.id = "note-001";
    note.origin = "audio_analysis";
    note.start_ns = 0;
    note.end_ns = 1'000'000'000;
    note.pitch_cents_a4 = -1200.0;
    note.frequency_hz = 220.0;
    note.midi_key_hint = 57;
    note.velocity = 90;
    note.confidence = Confidence{"pitch", 0.999, "0..1", "yin", "experimental-0.1", false};
    note.source_refs.push_back({"audio-001", 0, 44100, 44100});
    note.provenance_refs.push_back("analysis-001");
    note.pitch_curve = PitchCurve{"linear", {{0, -1200.0, 220.0, std::nullopt}, {1'000'000'000, -1150.0, 226.0, std::nullopt}}};
    note.expression_curves.push_back({"amplitude", "normalized", "linear", {{0, 0.2}, {1'000'000'000, 0.8}}});
    d.tracks.push_back({"lead", std::string("Lead humming"), "lead", {note}});
    d.extensions.emplace("producer", std::make_shared<ExtensionValue>(ExtensionValue{std::string("HMS experimental")}));
    return d;
}

static void require(bool condition, const char* expression, int line) {
    if (!condition) {
        std::cerr << "FAIL line " << line << ": " << expression << '\n';
        std::exit(1);
    }
}
#define REQUIRE(expression) require((expression), #expression, __LINE__)

static bool has_code(const ValidationResult& result, DiagnosticCode code) {
    for (const auto& diagnostic : result.diagnostics) {
        if (diagnostic.code == code) return true;
    }
    return false;
}

int main() {
    auto document = valid_document();
    REQUIRE(validate(document).ok());
    REQUIRE(document.tracks[0].events[0].pitch_curve->points[1].pitch_cents_a4 == -1150.0);
    REQUIRE(std::get<std::int64_t>(document.provenance[0].parameters.at("frame_size_samples")->value) == 2048);

    auto empty_tracks = document;
    empty_tracks.tracks.clear();
    REQUIRE(has_code(validate(empty_tracks), DiagnosticCode::EmptyTracks));

    auto bad_confidence = document;
    bad_confidence.tracks[0].events[0].confidence->value = 1.2;
    REQUIRE(has_code(validate(bad_confidence), DiagnosticCode::InvalidConfidence));

    auto dangling_source = document;
    dangling_source.tracks[0].events[0].source_refs[0].source_id = "missing";
    REQUIRE(has_code(validate(dangling_source), DiagnosticCode::InvalidSourceSpan));

    auto cycle = document;
    cycle.provenance.push_back({"post-process", "smoothing", "1", {}, {"analysis-001"}});
    cycle.provenance[0].input_refs = {"post-process"};
    REQUIRE(has_code(validate(cycle), DiagnosticCode::ProvenanceCycle));

    auto ambiguous = document;
    ambiguous.sources[0].id = "analysis-001";
    REQUIRE(has_code(validate(ambiguous), DiagnosticCode::AmbiguousSourceProvenanceId));

    auto unordered_curve = document;
    unordered_curve.tracks[0].events[0].pitch_curve->points[1].time_ns = 0;
    REQUIRE(has_code(validate(unordered_curve), DiagnosticCode::InvalidCurve));

    auto fractional_span = document;
    fractional_span.sources[0].duration_ns = 1'000'022'675;
    fractional_span.tracks[0].events[0].end_ns = 1'000'022'675;
    fractional_span.tracks[0].events[0].source_refs[0].end_sample = 44'101;
    REQUIRE(validate(fractional_span).ok());
    fractional_span.tracks[0].events[0].source_refs[0].end_sample = 44'102;
    REQUIRE(has_code(validate(fractional_span), DiagnosticCode::InvalidSourceSpan));

    auto bad_tempo = document;
    bad_tempo.tempo_map = {{0, 120.0}, {0, 130.0}};
    REQUIRE(has_code(validate(bad_tempo), DiagnosticCode::InvalidTempo));

    auto deep_chain = document;
    deep_chain.provenance.clear();
    for (int i = 0; i < 5000; ++i) {
        const auto id = "stage-" + std::to_string(i);
        const auto next = i == 4999 ? "root" : "stage-" + std::to_string(i + 1);
        deep_chain.provenance.push_back({id, "stage", "1", {}, {next}});
    }
    deep_chain.provenance.push_back({"root", "root", "1", {}, {"audio-001"}});
    deep_chain.tracks[0].events[0].provenance_refs = {"stage-0"};
    REQUIRE(validate(deep_chain).ok());

    auto null_extension = document;
    null_extension.extensions["null-value"] = nullptr;
    REQUIRE(has_code(validate(null_extension), DiagnosticCode::InvalidExtension));

    auto null_provenance_parameter = document;
    null_provenance_parameter.provenance[0].parameters["null-value"] = nullptr;
    REQUIRE(has_code(validate(null_provenance_parameter), DiagnosticCode::InvalidExtension));

    auto null_top_level_extension = document;
    null_top_level_extension.extensions["null-value"] = nullptr;
    REQUIRE(has_code(validate(null_top_level_extension), DiagnosticCode::InvalidExtension));

    auto cyclic_extension = document;
    auto cyclic_node = std::make_shared<ExtensionValue>();
    ExtensionObject cyclic_object;
    cyclic_object.emplace("self", cyclic_node);
    cyclic_node->value = cyclic_object;
    cyclic_extension.extensions["cycle"] = cyclic_node;
    REQUIRE(has_code(validate(cyclic_extension), DiagnosticCode::InvalidExtension));
    std::get<ExtensionObject>(cyclic_node->value).clear(); // Break the test-owned shared_ptr cycle.

    auto nonfinite_extension = document;
    auto nonfinite_node = std::make_shared<ExtensionValue>();
    nonfinite_node->value = std::numeric_limits<double>::infinity();
    nonfinite_extension.extensions["nonfinite"] = nonfinite_node;
    REQUIRE(has_code(validate(nonfinite_extension), DiagnosticCode::InvalidExtension));

    auto shared_extension = document;
    auto shared_node = std::make_shared<ExtensionValue>();
    shared_node->value = std::string("shared value");
    shared_extension.extensions["shared-a"] = shared_node;
    shared_extension.extensions["shared-b"] = shared_node;
    REQUIRE(validate(shared_extension).ok());

    auto deep_extension = document;
    auto deep_node = std::make_shared<ExtensionValue>();
    auto deep_cursor = deep_node;
    for (int i = 0; i < 2000; ++i) {
        auto child = std::make_shared<ExtensionValue>();
        ExtensionObject object;
        object.emplace("n", child);
        deep_cursor->value = std::move(object);
        deep_cursor = std::move(child);
    }
    deep_cursor->value = std::string("leaf");
    deep_extension.extensions["deep"] = deep_node;
    REQUIRE(validate(deep_extension).ok());
    deep_cursor = deep_node;
    for (int i = 0; i < 2000; ++i) {
        auto& object = std::get<ExtensionObject>(deep_cursor->value);
        auto child = object.at("n");
        object.clear();
        deep_cursor = std::move(child);
    }

    auto saturated_sample_bound = document;
    saturated_sample_bound.sources[0].duration_ns = std::numeric_limits<TimestampNs>::max();
    saturated_sample_bound.sources[0].sample_rate_hz = std::numeric_limits<std::uint64_t>::max();
    saturated_sample_bound.tracks[0].events[0].source_refs[0].sample_rate_hz =
        std::numeric_limits<std::uint64_t>::max();
    saturated_sample_bound.tracks[0].events[0].source_refs[0].end_sample =
        static_cast<SampleIndex>(std::numeric_limits<std::int64_t>::max());
    REQUIRE(validate(saturated_sample_bound).ok());

    auto zero_duration_span = document;
    zero_duration_span.sources[0].duration_ns = 0;
    REQUIRE(has_code(validate(zero_duration_span), DiagnosticCode::InvalidSourceSpan));

    std::cout << "HMS experimental UMEM domain tests passed\n";
}
