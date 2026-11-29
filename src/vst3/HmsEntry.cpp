#include "HmsProcessor.h"
#include "HmsController.h"
#include "HmsIds.h"
#include "public.sdk/source/main/pluginfactory.h"

#define HMS_VERSION_STR "0.1.0"
#define HMS_COMPANY "HUMMING MIDI STUDIO"
#define HMS_URL "https://github.com/elhosenym149-coder/HUMMING-MIDI-STUDIO"
#define HMS_EMAIL ""

using hms::vst3::HmsProcessor;
using hms::vst3::HmsController;
using hms::vst3::kHmsProcessorUID;
using hms::vst3::kHmsControllerUID;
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

DEF_CLASS2(INLINE_UID_FROM_FUID(kHmsControllerUID),
           PClassInfo::kManyInstances,
           kVstComponentControllerClass,
           "HUMMING MIDI STUDIO Controller",
           0,
           "",
           HMS_VERSION_STR,
           kVstVersionString,
           HmsController::createInstance)

END_FACTORY
