#include "HmsProcessor.h"
#include "public.sdk/source/main/pluginfactory.h"

#define HMS_VERSION_STR "0.1.0"
#define HMS_COMPANY "HUMMING MIDI STUDIO"
#define HMS_URL "https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO"
#define HMS_EMAIL "support@example.invalid"

namespace {
const Steinberg::FUID kHmsProcessorUID(
    0x7C3D51A2, 0xB6E24F19, 0x9A0C7D31, 0xE5F28460);
}

using hms::vst3::HmsProcessor;
using namespace Steinberg::Vst;

BEGIN_FACTORY_DEF(HMS_COMPANY, HMS_URL, HMS_EMAIL)

DEF_CLASS2(INLINE_UID_FROM_FUID(kHmsProcessorUID),
           PClassInfo::kManyInstances,
           kVstAudioEffectClass,
           "HUMMING MIDI STUDIO",
           Vst::kDistributable,
           "Fx|Analyzer",
           HMS_VERSION_STR,
           kVstVersionString,
           HmsProcessor::createInstance)

END_FACTORY
