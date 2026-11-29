#pragma once

#include "public.sdk/source/vst/vsteditcontroller.h"

namespace hms::vst3 {

class HmsController final : public Steinberg::Vst::EditController {
public:
    static Steinberg::FUnknown* createInstance(void*);
    Steinberg::tresult PLUGIN_API initialize(Steinberg::FUnknown* context) SMTG_OVERRIDE;
};

} // namespace hms::vst3
