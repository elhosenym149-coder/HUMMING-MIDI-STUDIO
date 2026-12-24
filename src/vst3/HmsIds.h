#pragma once

#include "pluginterfaces/base/funknown.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"

namespace hms::vst3 {

inline const Steinberg::FUID kHmsProcessorUID(
    0x7C3D51A2, 0xB6E24F19, 0x9A0C7D31, 0xE5F28460);
inline const Steinberg::FUID kHmsControllerUID(
    0x4E3A2D91, 0x8C754B6F, 0xA1D9E2C3, 0x5B7F4086);

enum HmsParameterId : Steinberg::Vst::ParamID {
    kMaqamParameter = 1000,
    kTonicParameter = 1001,
    kInterpretationParameter = 1002,
    kGateThresholdParameter = 1003,
    kPitchBendRangeParameter = 1004,
    kBypassParameter = 1005,
    kMidiChannelParameter = 1006,
    kMidiVelocityParameter = 1007,
    kNoteStabilityParameter = 1008,
    kInputModeParameter = 1009,
    kTargetInstrumentParameter = 1010,
    kVirtualMidiKeyboardParameter = 1011,
    kVirtualMidiStatusParameter = 1012,
    kCaptureEnabledParameter = 1013,
    kManualTempoParameter = 1014,
    kHostTempoSyncParameter = 1015,
    kTakeSelectionParameter = 1016,
    kRefreshTakesParameter = 1017,
    kExportMidiParameter = 1018,
    kExportStatusParameter = 1019,
    kCheckExportStatusParameter = 1020
};

} // namespace hms::vst3
