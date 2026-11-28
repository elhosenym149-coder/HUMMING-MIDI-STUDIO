#include <string_view>
#include <type_traits>

int main() {
    constexpr std::string_view label{"HMS"};
    static_assert(label.size() == 3, "C++17 constexpr string_view support is required");
    static_assert(std::is_integral_v<int>, "C++17 type traits support is required");
    if (label != "HMS") {
        return 1;
    }
    return 0;
}
