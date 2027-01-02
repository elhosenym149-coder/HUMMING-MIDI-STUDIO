#pragma once

#include "core/MaqamMidiTransformer.h"
#include "core/StandardMidiFileReader.h"
#include "core/UniversalMidiCompositionPipeline.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hms::core {

struct MidiImportCompositionRequest {
    StandardMidiFileReaderOptions readerOptions;
    std::size_t sourceTrackIndex{0};
    bool transformToMaqam{false};
    MaqamMidiTransformOptions transformOptions;
    std::vector<ArrangementSourceNote> targetMelody;
    UniversalMidiCompositionRequest composition;
};

struct MidiImportCompositionSummary {
    std::size_t sourceTrackIndex{0};
    std::string sourceTrackName;
    std::uint32_t sourceNoteCount{0};
    std::uint32_t transformedNoteCount{0};
    std::vector<std::string> warnings;
    UniversalMidiCompositionSummary composition;
};

class MidiImportCompositionWorkflow {
public:
    // Complete offline workflow: SMF bytes -> explicit track selection ->
    // optional maqam transform -> multi-role arrangement -> Type-1 SMF bytes.
    static bool run(
        const std::vector<std::uint8_t>& sourceMidiBytes,
        const MidiImportCompositionRequest& request,
        std::vector<std::uint8_t>& outputMidiBytes,
        MidiImportCompositionSummary& summary,
        std::string& error) {
        outputMidiBytes.clear();
        summary = {};
        error.clear();

        StandardMidiFileDocument document;
        if (!StandardMidiFileReader::decode(
                sourceMidiBytes, request.readerOptions, document, error))
            return false;
        if (request.sourceTrackIndex >= document.tracks.size()) {
            error = "selected MIDI track index is outside the imported document";
            return false;
        }

        const auto& selected = document.tracks[request.sourceTrackIndex];
        if (selected.notes.empty()) {
            error = "selected MIDI track contains no completed note events";
            return false;
        }

        std::vector<ArrangementSourceNote> melody;
        melody.reserve(selected.notes.size());
        for (const auto& imported : selected.notes)
            melody.push_back(imported.note);
        summary.sourceTrackIndex = request.sourceTrackIndex;
        summary.sourceTrackName = selected.name;
        summary.sourceNoteCount = static_cast<std::uint32_t>(melody.size());
        summary.warnings = document.warnings;
        if (!selected.pitchBends.empty()) {
            summary.warnings.push_back(
                "Selected track contains pitch bends; raw bends are not yet applied to note-level maqam transformation.");
        }

        if (request.transformToMaqam) {
            std::vector<ArrangementSourceNote> transformed;
            MaqamMidiTransformSummary transformSummary;
            if (!MaqamMidiTransformer::transform(
                    melody, request.targetMelody, request.transformOptions,
                    transformed, transformSummary)) {
                error = "selected MIDI track could not be transformed with the requested maqam constraints";
                summary = {};
                return false;
            }
            melody.swap(transformed);
            summary.transformedNoteCount =
                static_cast<std::uint32_t>(melody.size());
            if (transformSummary.rejectedByAdjustmentLimit > 0) {
                summary.warnings.push_back(
                    "Some notes were omitted because they exceeded the configured pitch-adjustment limit.");
            }
        } else {
            summary.transformedNoteCount =
                static_cast<std::uint32_t>(melody.size());
        }

        if (melody.empty() || !UniversalMidiCompositionPipeline::compose(
                melody, request.composition, outputMidiBytes,
                summary.composition)) {
            error = "composition pipeline rejected the selected MIDI track or composition settings";
            outputMidiBytes.clear();
            summary = {};
            return false;
        }
        return true;
    }
};

} // namespace hms::core
