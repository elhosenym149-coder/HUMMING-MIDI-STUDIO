#include "hms/experimental/umem.hpp"

#include <algorithm>
#include <cmath>
#include <cctype>
#include <limits>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace hms::experimental::umem {
namespace {

void add(ValidationResult& result, DiagnosticCode code, std::string path, std::string message) {
    result.diagnostics.push_back({code, std::move(path), std::move(message)});
}

bool finite(double value) { return std::isfinite(value); }

bool valid_confidence(const Confidence& confidence, const std::string& path, ValidationResult& result) {
    bool valid = true;
    const auto fail = [&](const std::string& message) {
        add(result, DiagnosticCode::InvalidConfidence, path, message);
        valid = false;
    };
    static const std::set<std::string> kinds{"pitch", "voicing", "onset", "event", "maqam"};
    if (kinds.count(confidence.kind) == 0) fail("unsupported confidence kind");
    if (!finite(confidence.value)) fail("confidence value must be finite");
    if (confidence.scale.empty()) fail("confidence scale must be non-empty");
    if (confidence.method.empty()) fail("confidence method must be non-empty");
    if (confidence.method_version.empty()) fail("confidence method_version must be non-empty");
    if (confidence.scale == "0..1" && finite(confidence.value) && (confidence.value < 0.0 || confidence.value > 1.0))
        fail("confidence value is outside declared 0..1 scale");
    if (confidence.calibrated_probability &&
        (confidence.scale != "0..1" || !finite(confidence.value) || confidence.value < 0.0 || confidence.value > 1.0))
        fail("calibrated probability must use scale 0..1 and lie within [0,1]");
    return valid;
}

bool valid_id(const std::string& id) { return !id.empty(); }

bool valid_sha256(const std::string& value) {
    return value.size() == 64 && std::all_of(value.begin(), value.end(), [](unsigned char ch) {
        return std::isxdigit(ch) != 0;
    });
}

std::string escape_pointer_segment(const std::string& segment) {
    std::string escaped;
    escaped.reserve(segment.size());
    for (const char ch : segment) {
        if (ch == '~') escaped += "~0";
        else if (ch == '/') escaped += "~1";
        else escaped += ch;
    }
    return escaped;
}

void validate_extension_value(const ExtensionValue& root, const std::string& root_path,
                              ValidationResult& result) {
    struct Frame {
        const ExtensionValue* value;
        std::string path;
        std::vector<std::pair<const ExtensionValue*, std::string>> children;
        std::size_t next_child{0};
        bool initialized{false};
    };

    // ExtensionObject uses shared_ptr to support a recursive value type. Treat
    // it as a tree at the boundary: reject pointer cycles and avoid recursive
    // C++ call-stack growth for deeply nested extension values.
    std::unordered_set<const ExtensionValue*> active;
    std::unordered_set<const ExtensionValue*> complete;
    std::vector<Frame> stack;
    stack.push_back({&root, root_path, {}, 0, false});

    while (!stack.empty()) {
        auto& frame = stack.back();
        if (!frame.initialized) {
            if (active.count(frame.value) != 0) {
                add(result, DiagnosticCode::InvalidExtension, frame.path,
                    "extension value graph must not contain cycles");
                stack.pop_back();
                continue;
            }
            if (complete.count(frame.value) != 0) {
                stack.pop_back();
                continue;
            }

            active.insert(frame.value);
            frame.initialized = true;
            if (const auto* number = std::get_if<double>(&frame.value->value)) {
                if (!finite(*number))
                    add(result, DiagnosticCode::InvalidExtension, frame.path,
                        "extension numeric value must be finite");
            } else if (const auto* array = std::get_if<ExtensionArray>(&frame.value->value)) {
                frame.children.reserve(array->size());
                for (std::size_t i = 0; i < array->size(); ++i)
                    frame.children.emplace_back(&(*array)[i],
                        frame.path + "/" + std::to_string(i));
            } else if (const auto* object = std::get_if<ExtensionObject>(&frame.value->value)) {
                frame.children.reserve(object->size());
                for (const auto& entry : *object) {
                    const auto child_path = frame.path + "/" + escape_pointer_segment(entry.first);
                    if (!entry.second) {
                        add(result, DiagnosticCode::InvalidExtension, child_path,
                            "extension value must not be null pointer");
                    } else {
                        frame.children.emplace_back(entry.second.get(), child_path);
                    }
                }
            }
        }

        if (frame.next_child < frame.children.size()) {
            const auto child = frame.children[frame.next_child++];
            if (active.count(child.first) != 0) {
                add(result, DiagnosticCode::InvalidExtension, child.second,
                    "extension value graph must not contain cycles");
            } else if (complete.count(child.first) == 0) {
                stack.push_back({child.first, child.second, {}, 0, false});
            }
        } else {
            active.erase(frame.value);
            complete.insert(frame.value);
            stack.pop_back();
        }
    }
}

std::optional<SampleIndex> maximum_exclusive_samples(TimestampNs duration_ns, std::uint64_t rate) {
    if (duration_ns < 0 || rate == 0) return std::nullopt;
    constexpr std::uint64_t billion = 1'000'000'000ULL;
    const auto duration = static_cast<std::uint64_t>(duration_ns);
    const std::uint64_t whole_seconds = duration / billion;
    const std::uint64_t fractional_ns = duration % billion;
    const auto max = std::numeric_limits<SampleIndex>::max();

    if (whole_seconds != 0 && rate > max / whole_seconds) return max;
    const std::uint64_t whole_samples = whole_seconds * rate;

    const std::uint64_t rate_whole = rate / billion;
    const std::uint64_t rate_fraction = rate % billion;
    // Both products are bounded below 2^64 by the 1e9 divisors.
    const std::uint64_t fractional_whole = fractional_ns * rate_whole;
    const std::uint64_t fractional_product = fractional_ns * rate_fraction;
    const std::uint64_t fractional_tail = fractional_product / billion +
        (fractional_product % billion == 0 ? 0ULL : 1ULL);
    if (fractional_whole > max - fractional_tail) return max;
    const std::uint64_t fractional_samples = fractional_whole + fractional_tail;
    if (whole_samples > max - fractional_samples) return max;
    return whole_samples + fractional_samples;
}

} // namespace

ValidationResult validate(const Document& document) {
    ValidationResult result;
    if (document.schema_version != "0.2-draft" || !valid_id(document.document_id) ||
        document.timebase_kind != "integer" || document.timebase_unit != "nanoseconds" ||
        !valid_id(document.timebase_origin)) {
        add(result, DiagnosticCode::InvalidEnvelope, "/", "unsupported or malformed UMEM draft envelope");
    }
    if (document.tracks.empty()) add(result, DiagnosticCode::EmptyTracks, "/tracks", "document must contain at least one track");

    std::unordered_set<std::string> source_ids;
    std::unordered_set<std::string> provenance_ids;
    std::unordered_set<std::string> track_ids;
    std::unordered_set<std::string> event_ids;
    std::unordered_map<std::string, const Source*> source_by_id;

    for (std::size_t i = 0; i < document.sources.size(); ++i) {
        const auto& source = document.sources[i];
        const auto path = "/sources/" + std::to_string(i);
        if (!valid_id(source.id) || !source_ids.insert(source.id).second)
            add(result, DiagnosticCode::DuplicateId, path + "/id", "source id must be non-empty and unique");
        else source_by_id.emplace(source.id, &source);
        static const std::set<std::string> source_types{"audio", "drawing", "midi", "generated"};
        if (source_types.count(source.type) == 0)
            add(result, DiagnosticCode::InvalidSource, path + "/type", "unsupported source type");
        if (source.type == "audio" &&
            (!source.sample_rate_hz || *source.sample_rate_hz == 0 || !source.channels || *source.channels == 0))
            add(result, DiagnosticCode::InvalidSource, path, "audio source requires positive sample rate and channel count");
        if (source.duration_ns && *source.duration_ns < 0)
            add(result, DiagnosticCode::InvalidSource, path + "/duration_ns", "source duration must be non-negative");
        if (source.content_sha256 && !valid_sha256(*source.content_sha256))
            add(result, DiagnosticCode::InvalidSource, path + "/content_sha256", "content hash must contain 64 hexadecimal characters");
        if (source.access_policy && *source.access_policy != "private" && *source.access_policy != "restricted" &&
            *source.access_policy != "redistributable" && *source.access_policy != "synthetic")
            add(result, DiagnosticCode::InvalidSource, path + "/access_policy", "unsupported source access policy");
    }

    for (std::size_t i = 0; i < document.provenance.size(); ++i) {
        const auto& record = document.provenance[i];
        const auto path = "/provenance/" + std::to_string(i);
        if (!valid_id(record.id) || !provenance_ids.insert(record.id).second)
            add(result, DiagnosticCode::DuplicateId, path + "/id", "provenance id must be non-empty and unique");
        if (record.method.empty() || record.method_version.empty())
            add(result, DiagnosticCode::InvalidProvenance, path, "provenance requires method and method_version");
        for (const auto& parameter : record.parameters) {
            const auto parameter_path = path + "/parameters/" + escape_pointer_segment(parameter.first);
            if (!parameter.second) add(result, DiagnosticCode::InvalidProvenance, parameter_path, "parameter value must not be null pointer");
            else validate_extension_value(*parameter.second, parameter_path, result);
        }
    }

    for (const auto& id : source_ids) {
        if (provenance_ids.count(id) != 0)
            add(result, DiagnosticCode::AmbiguousSourceProvenanceId, "/", "source and provenance IDs must not collide: " + id);
    }
    std::unordered_map<std::string, std::vector<std::string>> provenance_graph;
    for (std::size_t i = 0; i < document.provenance.size(); ++i) {
        const auto& record = document.provenance[i];
        const auto path = "/provenance/" + std::to_string(i) + "/input_refs";
        auto& edges = provenance_graph[record.id];
        for (const auto& ref : record.input_refs) {
            if (source_ids.count(ref) == 0 && provenance_ids.count(ref) == 0)
                add(result, DiagnosticCode::InvalidProvenance, path, "input reference does not resolve: " + ref);
            if (ref == record.id)
                add(result, DiagnosticCode::InvalidProvenance, path, "provenance record cannot reference itself");
            if (provenance_ids.count(ref) != 0) edges.push_back(ref);
        }
    }

    // Iterative three-colour DFS: no recursion depth dependency.
    std::unordered_map<std::string, unsigned char> state;
    for (const auto& entry : provenance_graph) {
        const auto& root = entry.first;
        if (state[root] != 0) continue;
        state[root] = 1;
        std::vector<std::pair<std::string, std::size_t>> stack{{root, 0}};
        while (!stack.empty()) {
            auto& frame = stack.back();
            const auto graph_it = provenance_graph.find(frame.first);
            static const std::vector<std::string> no_edges;
            const auto& edges = graph_it == provenance_graph.end() ? no_edges : graph_it->second;
            if (frame.second >= edges.size()) {
                state[frame.first] = 2;
                stack.pop_back();
                continue;
            }
            const auto dependency = edges[frame.second++];
            const auto dependency_state = state[dependency];
            if (dependency_state == 1) {
                add(result, DiagnosticCode::ProvenanceCycle, "/provenance", "provenance dependency cycle detected at: " + dependency);
            } else if (dependency_state == 0) {
                state[dependency] = 1;
                stack.emplace_back(dependency, 0);
            }
        }
    }

    std::vector<TimestampNs> tempo_times;
    for (std::size_t i = 0; i < document.tempo_map.size(); ++i) {
        const auto& point = document.tempo_map[i];
        if (!finite(point.bpm) || point.bpm <= 0.0)
            add(result, DiagnosticCode::InvalidTempo, "/tempo_map/" + std::to_string(i) + "/bpm", "tempo must be finite and positive");
        tempo_times.push_back(point.time_ns);
    }
    if (!std::is_sorted(tempo_times.begin(), tempo_times.end()) ||
        std::adjacent_find(tempo_times.begin(), tempo_times.end()) != tempo_times.end())
        add(result, DiagnosticCode::InvalidTempo, "/tempo_map", "tempo timestamps must be strictly increasing");

    for (const auto& extension : document.extensions) {
        const auto extension_path = "/extensions/" + escape_pointer_segment(extension.first);
        if (!extension.second) add(result, DiagnosticCode::InvalidProvenance, extension_path, "extension value must not be null pointer");
        else validate_extension_value(*extension.second, extension_path, result);
    }

    if (document.interpretation) {
        const auto& interpretation = *document.interpretation;
        if (interpretation.tonic_cents_a4 && !finite(*interpretation.tonic_cents_a4))
            add(result, DiagnosticCode::InvalidInterpretation, "/interpretation/tonic_cents_a4", "tonic pitch must be finite");
        if (interpretation.policy && *interpretation.policy != "strict" &&
            *interpretation.policy != "expressive" && *interpretation.policy != "raw")
            add(result, DiagnosticCode::InvalidInterpretation, "/interpretation/policy", "unsupported interpretation policy");
    }

    for (std::size_t ti = 0; ti < document.tracks.size(); ++ti) {
        const auto& track = document.tracks[ti];
        const auto track_path = "/tracks/" + std::to_string(ti);
        if (!valid_id(track.id) || !track_ids.insert(track.id).second)
            add(result, DiagnosticCode::DuplicateId, track_path + "/id", "track id must be non-empty and unique");
        if (track.role.empty()) add(result, DiagnosticCode::InvalidEvent, track_path + "/role", "track role must be non-empty");

        for (std::size_t ei = 0; ei < track.events.size(); ++ei) {
            const auto& event = track.events[ei];
            const auto path = track_path + "/events/" + std::to_string(ei);
            if (!valid_id(event.id) || !event_ids.insert(event.id).second)
                add(result, DiagnosticCode::DuplicateId, path + "/id", "event id must be non-empty and globally unique");
            if (event.origin != "audio_analysis" && event.origin != "manual" && event.origin != "generated")
                add(result, DiagnosticCode::InvalidEvent, path + "/origin", "unsupported event origin");
            if (event.start_ns >= event.end_ns)
                add(result, DiagnosticCode::InvalidEvent, path, "note must satisfy start_ns < end_ns");
            if (!finite(event.pitch_cents_a4))
                add(result, DiagnosticCode::InvalidEvent, path + "/pitch_cents_a4", "pitch must be finite");
            if (event.frequency_hz && (!finite(*event.frequency_hz) || *event.frequency_hz <= 0.0))
                add(result, DiagnosticCode::InvalidEvent, path + "/frequency_hz", "frequency must be finite and positive");
            if (event.midi_key_hint && (*event.midi_key_hint < 0 || *event.midi_key_hint > 127))
                add(result, DiagnosticCode::InvalidEvent, path + "/midi_key_hint", "MIDI key hint must be in 0..127");
            if (event.velocity && (*event.velocity < 0 || *event.velocity > 127))
                add(result, DiagnosticCode::InvalidEvent, path + "/velocity", "velocity must be in 0..127");
            if (event.confidence) valid_confidence(*event.confidence, path + "/confidence", result);

            if (event.provenance_refs.empty())
                add(result, DiagnosticCode::InvalidProvenance, path + "/provenance_refs", "note requires provenance references");
            for (const auto& ref : event.provenance_refs) {
                if (provenance_ids.count(ref) == 0)
                    add(result, DiagnosticCode::InvalidProvenance, path + "/provenance_refs", "provenance reference does not resolve: " + ref);
            }

            if (event.origin == "audio_analysis" && event.source_refs.empty())
                add(result, DiagnosticCode::InvalidSourceSpan, path + "/source_refs", "audio-derived note requires source spans");
            for (std::size_t si = 0; si < event.source_refs.size(); ++si) {
                const auto& span = event.source_refs[si];
                const auto span_path = path + "/source_refs/" + std::to_string(si);
                const auto source_it = source_by_id.find(span.source_id);
                if (source_it == source_by_id.end()) {
                    add(result, DiagnosticCode::InvalidSourceSpan, span_path, "source reference does not resolve");
                    continue;
                }
                const auto& source = *source_it->second;
                if (source.type != "audio") add(result, DiagnosticCode::InvalidSourceSpan, span_path, "sample span must reference an audio source");
                if (span.start_sample >= span.end_sample || span.end_sample > static_cast<SampleIndex>(std::numeric_limits<std::int64_t>::max()))
                    add(result, DiagnosticCode::InvalidSourceSpan, span_path, "sample span must be ordered and fit signed int64");
                if (span.sample_rate_hz == 0 || !source.sample_rate_hz || span.sample_rate_hz != *source.sample_rate_hz)
                    add(result, DiagnosticCode::InvalidSourceSpan, span_path, "sample rate must be positive and match the source");
                if (source.duration_ns && *source.duration_ns >= 0 && span.sample_rate_hz > 0) {
                    const auto maximum = maximum_exclusive_samples(*source.duration_ns, span.sample_rate_hz);
                    if (maximum && span.end_sample > *maximum)
                        add(result, DiagnosticCode::InvalidSourceSpan, span_path, "sample span exceeds source duration");
                }
            }

            if (event.pitch_curve) {
                const auto& curve = *event.pitch_curve;
                const auto curve_path = path + "/pitch_curve";
                if (curve.interpolation != "linear" || curve.points.size() < 2)
                    add(result, DiagnosticCode::InvalidCurve, curve_path, "pitch curve requires at least two points and linear interpolation");
                TimestampNs previous = std::numeric_limits<TimestampNs>::min();
                bool first = true;
                for (std::size_t pi = 0; pi < curve.points.size(); ++pi) {
                    const auto& point = curve.points[pi];
                    const auto point_path = curve_path + "/points/" + std::to_string(pi);
                    if ((!first && point.time_ns <= previous) || point.time_ns < event.start_ns || point.time_ns > event.end_ns)
                        add(result, DiagnosticCode::InvalidCurve, point_path + "/time_ns", "pitch curve times must increase strictly within the note");
                    previous = point.time_ns;
                    first = false;
                    if (!finite(point.pitch_cents_a4)) add(result, DiagnosticCode::InvalidCurve, point_path, "pitch curve value must be finite");
                    if (point.frequency_hz && (!finite(*point.frequency_hz) || *point.frequency_hz <= 0.0))
                        add(result, DiagnosticCode::InvalidCurve, point_path + "/frequency_hz", "frequency must be finite and positive");
                    if (point.confidence) valid_confidence(*point.confidence, point_path + "/confidence", result);
                }
            }

            for (std::size_t ci = 0; ci < event.expression_curves.size(); ++ci) {
                const auto& curve = event.expression_curves[ci];
                const auto curve_path = path + "/expression_curves/" + std::to_string(ci);
                if (curve.parameter.empty() || curve.unit.empty() || curve.interpolation != "linear" || curve.points.size() < 2)
                    add(result, DiagnosticCode::InvalidCurve, curve_path, "expression curve requires parameter, unit, two points, and linear interpolation");
                TimestampNs previous = std::numeric_limits<TimestampNs>::min();
                bool first = true;
                for (std::size_t pi = 0; pi < curve.points.size(); ++pi) {
                    const auto& point = curve.points[pi];
                    const auto point_path = curve_path + "/points/" + std::to_string(pi);
                    if ((!first && point.time_ns <= previous) || point.time_ns < event.start_ns || point.time_ns > event.end_ns)
                        add(result, DiagnosticCode::InvalidCurve, point_path + "/time_ns", "expression curve times must increase strictly within the note");
                    previous = point.time_ns;
                    first = false;
                    if (!finite(point.value)) add(result, DiagnosticCode::InvalidCurve, point_path + "/value", "expression value must be finite");
                }
            }
        }
    }
    return result;
}

} // namespace hms::experimental::umem
