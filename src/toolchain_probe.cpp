#include <iostream>
#include <string_view>

int main() {
    constexpr std::string_view project_name{"HUMMING MIDI STUDIO"};
    constexpr int required_standard = 17;

#if __cplusplus >= 201703L
    constexpr bool cpp17_available = true;
#elif defined(_MSVC_LANG) && _MSVC_LANG >= 201703L
    constexpr bool cpp17_available = true;
#else
    constexpr bool cpp17_available = false;
#endif

    std::cout << project_name << '\n';
    std::cout << "C++17 available: " << (cpp17_available ? "yes" : "no") << '\n';
    std::cout << "Required standard: C++" << required_standard << '\n';
    return cpp17_available ? 0 : 1;
}
