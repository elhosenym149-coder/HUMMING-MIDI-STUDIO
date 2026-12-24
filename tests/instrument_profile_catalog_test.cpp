#include "core/InstrumentProfileCatalog.h"

#include <cassert>

int main() {
    using namespace hms::core;
    const auto profiles = InstrumentProfileCatalog::builtIn();
    assert(profiles.size() == 42);
    for (const auto& profile : profiles) assert(profile.isValid());

    // Catalog order is a contract with HmsController's target-instrument menu:
    // profile index 0 corresponds to menu index 2, through profile 41 -> menu 43.
    assert(profiles.front().id == "guitar");
    assert(profiles[6].id == "piano");
    assert(profiles[14].id == "string-section");
    assert(profiles[24].id == "oud");
    assert(profiles[34].id == "drum-kit");
    assert(profiles.back().id == "custom");

    InstrumentProfile oud;
    assert(InstrumentProfileCatalog::find("oud", oud));
    assert(oud.displayName == "Oud" && oud.supportsPitchBend);
    assert(oud.routeArticulation(static_cast<std::uint16_t>(ArticulationKind::Slide)) != nullptr);

    InstrumentProfile darbuka;
    assert(InstrumentProfileCatalog::find("darbuka", darbuka));
    assert(!darbuka.supportsPitchBend && !darbuka.supportsExpression);

    InstrumentProfile unknown;
    assert(!InstrumentProfileCatalog::find("not-a-real-instrument", unknown));
    return 0;
}
