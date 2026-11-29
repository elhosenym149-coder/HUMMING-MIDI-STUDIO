cmake_minimum_required(VERSION 3.20)

project(HummingMidiStudioExperimental
    VERSION 0.1.0
    DESCRIPTION "HMS experimental offline pitch analysis and toolchain verification"
    LANGUAGES CXX
)

message(STATUS "HMS C++ compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "HMS C++ compiler path: ${CMAKE_CXX_COMPILER}")

include(CTest)

add_executable(hms_toolchain_probe src/toolchain_probe.cpp)
target_compile_features(hms_toolchain_probe PRIVATE cxx_std_17)
set_target_properties(hms_toolchain_probe PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(hms_toolchain_probe PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_toolchain_probe PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(hms_yin_experiment
    experiments/yin_baseline/src/yin.cpp
    experiments/yin_baseline/src/wav_reader.cpp
)
target_include_directories(hms_yin_experiment PUBLIC
    experiments/yin_baseline/include
)
target_compile_features(hms_yin_experiment PUBLIC cxx_std_17)
set_target_properties(hms_yin_experiment PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(hms_yin_experiment PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_yin_experiment PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(hms_yin_probe
    experiments/yin_baseline/src/yin_probe.cpp
)
target_link_libraries(hms_yin_probe PRIVATE hms_yin_experiment)
target_compile_features(hms_yin_probe PRIVATE cxx_std_17)
set_target_properties(hms_yin_probe PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
if(MSVC)
    target_compile_options(hms_yin_probe PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_yin_probe PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(hms_umem_experiment
    experiments/umem_core/src/umem.cpp
)
target_include_directories(hms_umem_experiment PUBLIC
    experiments/umem_core/include
)
target_compile_features(hms_umem_experiment PUBLIC cxx_std_17)
set_target_properties(hms_umem_experiment PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
if(MSVC)
    target_compile_options(hms_umem_experiment PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_umem_experiment PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_executable(hms_yin_experiment_test
        experiments/yin_baseline/tests/yin_test.cpp
    )
    target_link_libraries(hms_yin_experiment_test PRIVATE hms_yin_experiment)
    target_compile_features(hms_yin_experiment_test PRIVATE cxx_std_17)
    set_target_properties(hms_yin_experiment_test PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
    )
    if(MSVC)
        target_compile_options(hms_yin_experiment_test PRIVATE /W4 /permissive-)
    else()
        target_compile_options(hms_yin_experiment_test PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME hms_yin_synthetic_baseline COMMAND hms_yin_experiment_test)

    add_executable(hms_umem_experiment_test
        experiments/umem_core/tests/umem_test.cpp
    )
    target_link_libraries(hms_umem_experiment_test PRIVATE hms_umem_experiment)
    target_compile_features(hms_umem_experiment_test PRIVATE cxx_std_17)
    set_target_properties(hms_umem_experiment_test PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
    )
    if(MSVC)
        target_compile_options(hms_umem_experiment_test PRIVATE /W4 /permissive-)
    else()
        target_compile_options(hms_umem_experiment_test PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME hms_umem_experimental_domain COMMAND hms_umem_experiment_test)

    add_executable(hms_toolchain_test tests/toolchain_test.cpp)
    target_compile_features(hms_toolchain_test PRIVATE cxx_std_17)
    set_target_properties(hms_toolchain_test PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
    )
    if(MSVC)
        target_compile_options(hms_toolchain_test PRIVATE /W4 /permissive-)
    else()
        target_compile_options(hms_toolchain_test PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME hms_cpp17_contract COMMAND hms_toolchain_test)
endif()
