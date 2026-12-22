#include "core/InstrumentProfileCatalog.h"
#include <cassert>

int main() {
    using namespace hms::core;
    const auto profiles = InstrumentProfileCatalog::builtIn();
    assert(profiles.size() == 9);
    for (const auto& profile : profiles) assert(profile.isValid());
    InstrumentProfile oud;
    assert(InstrumentProfileCatalog::find("oud", oud));
    assert(oud.displayName == "Oud" && oud.supportsPitchBend);
    assert(oud.routeArticulation(static_cast<std::uint16_t>(ArticulationKind::Slide)) != nullptr);
    InstrumentProfile unknown;
    assert(!InstrumentProfileCatalog::find("not-a-real-instrument", unknown));
    return 0;
}
