cmake_minimum_required(VERSION 3.25)

project(HummingMidiStudioExperimental
    VERSION 0.1.0
    DESCRIPTION "Live voice-to-MIDI VST3 studio with Arabic maqam interpretation"
    LANGUAGES CXX
)

message(STATUS "HMS C++ compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "HMS C++ compiler path: ${CMAKE_CXX_COMPILER}")

include(CTest)
find_package(Threads REQUIRED)

add_library(hms_pitch_tracker src/dsp/PitchTracker.cpp src/dsp/PercussionOnsetDetector.cpp)
target_include_directories(hms_pitch_tracker PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(hms_pitch_tracker PUBLIC cxx_std_17)
set_target_properties(hms_pitch_tracker PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
if(MSVC)
    target_compile_options(hms_pitch_tracker PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_pitch_tracker PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(hms_maqam_interpreter src/dsp/MaqamInterpreter.cpp)
target_include_directories(hms_maqam_interpreter PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(hms_maqam_interpreter PUBLIC cxx_std_17)
set_target_properties(hms_maqam_interpreter PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)

# Shared non-real-time capture engine used by native tests and the VST3 target.
# The host audio callback only enqueues fixed-size events; session processing
# and note segmentation remain on the worker thread.
add_library(hms_performance_capture
    src/core/PerformanceCaptureWorker.cpp
    src/core/PreRecordSessionEngine.cpp
    src/core/PerformanceQuantizer.cpp
    src/core/NoteSegmenter.cpp)
target_include_directories(hms_performance_capture PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(hms_performance_capture PUBLIC cxx_std_17)
target_link_libraries(hms_performance_capture PUBLIC Threads::Threads)
set_target_properties(hms_performance_capture PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO
    POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(hms_performance_capture PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_performance_capture PRIVATE -Wall -Wextra -Wpedantic)
endif()

# OS MIDI output bridge. The Windows implementation uses WinMM so that
# virtual endpoints created by a MIDI port provider are visible to HMS.
# Background MIDI encoding and atomic file export. This target is shared by the VST3
# plug-in and native tests; callers must start/poll it from non-audio threads.
add_library(hms_midi_export
    src/core/PerformanceTakeMidiExportWorker.cpp
    src/core/PerformanceTakeMidiExporter.cpp
    src/core/StandardMidiFileWriter.cpp
    src/core/StandardMidiFileReader.cpp
    src/core/MidiExpressionProjector.cpp)
target_include_directories(hms_midi_export PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(hms_midi_export PUBLIC cxx_std_17)
target_link_libraries(hms_midi_export PUBLIC Threads::Threads)
set_target_properties(hms_midi_export PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO
    POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(hms_midi_export PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_midi_export PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(hms_virtual_midi_output src/bridge/VirtualMidiOutput.cpp src/bridge/VirtualMidiWorker.cpp)
target_include_directories(hms_virtual_midi_output PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(hms_virtual_midi_output PUBLIC cxx_std_17)
target_link_libraries(hms_virtual_midi_output PUBLIC Threads::Threads)
set_target_properties(hms_virtual_midi_output PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO
    POSITION_INDEPENDENT_CODE ON)
add_executable(hms-midi-compose src/tools/hms_midi_compose.cpp)
target_include_directories(hms-midi-compose PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_features(hms-midi-compose PRIVATE cxx_std_17)
target_link_libraries(hms-midi-compose PRIVATE hms_midi_export)
set_target_properties(hms-midi-compose PROPERTIES
    CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
if(MSVC)
    target_compile_options(hms-midi-compose PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms-midi-compose PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_link_libraries(hms_virtual_midi_output PRIVATE winmm)
endif()
if(MSVC)
    target_compile_options(hms_virtual_midi_output PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_virtual_midi_output PRIVATE -Wall -Wextra -Wpedantic)
endif()
if(MSVC)
    target_compile_options(hms_maqam_interpreter PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_maqam_interpreter PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_test(NAME hms_midi_compose_help COMMAND hms-midi-compose --help)
    add_test(NAME hms_midi_compose_invalid_args COMMAND hms-midi-compose --unknown)
    set_tests_properties(hms_midi_compose_invalid_args PROPERTIES WILL_FAIL TRUE)

    add_executable(hms_virtual_midi_output_test tests/virtual_midi_output_test.cpp)
    target_link_libraries(hms_virtual_midi_output_test PRIVATE hms_virtual_midi_output)
    target_compile_features(hms_virtual_midi_output_test PRIVATE cxx_std_17)
    add_test(NAME hms_virtual_midi_output COMMAND hms_virtual_midi_output_test)

    add_executable(hms_percussion_onset_test tests/percussion_onset_test.cpp)
    target_include_directories(hms_percussion_onset_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(hms_percussion_onset_test PRIVATE hms_pitch_tracker)
    target_compile_features(hms_percussion_onset_test PRIVATE cxx_std_17)
    add_test(NAME hms_percussion_onset COMMAND hms_percussion_onset_test)

    add_executable(hms_pitch_event_adapter_test tests/pitch_event_adapter_test.cpp)
    target_include_directories(hms_pitch_event_adapter_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(hms_pitch_event_adapter_test PRIVATE hms_pitch_tracker)
    target_compile_features(hms_pitch_event_adapter_test PRIVATE cxx_std_17)
    add_test(NAME hms_pitch_event_adapter COMMAND hms_pitch_event_adapter_test)

    add_executable(hms_note_segmenter_test tests/note_segmenter_test.cpp src/core/NoteSegmenter.cpp)
    target_include_directories(hms_note_segmenter_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(hms_note_segmenter_test PRIVATE hms_maqam_interpreter)
    target_compile_features(hms_note_segmenter_test PRIVATE cxx_std_17)
    add_test(NAME hms_note_segmenter COMMAND hms_note_segmenter_test)

    add_executable(hms_pitch_contour_recorder_test tests/pitch_contour_recorder_test.cpp src/core/PitchContourRecorder.cpp)
    target_include_directories(hms_pitch_contour_recorder_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(hms_pitch_contour_recorder_test PRIVATE hms_maqam_interpreter)
    target_compile_features(hms_pitch_contour_recorder_test PRIVATE cxx_std_17)
    add_test(NAME hms_pitch_contour_recorder COMMAND hms_pitch_contour_recorder_test)

    add_executable(hms_expression_extractor_test tests/expression_extractor_test.cpp src/core/ExpressionExtractor.cpp)
    target_include_directories(hms_expression_extractor_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_expression_extractor_test PRIVATE cxx_std_17)
    add_test(NAME hms_expression_extractor COMMAND hms_expression_extractor_test)

    add_executable(hms_performance_event_model_test tests/performance_event_model_test.cpp)
    target_include_directories(hms_performance_event_model_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_performance_event_model_test PRIVATE cxx_std_17)
    add_test(NAME hms_performance_event_model COMMAND hms_performance_event_model_test)

    add_executable(hms_midi_expression_projector_test
        tests/midi_expression_projector_test.cpp
        src/core/MidiExpressionProjector.cpp)
    target_include_directories(hms_midi_expression_projector_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_midi_expression_projector_test PRIVATE cxx_std_17)
    set_target_properties(hms_midi_expression_projector_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_midi_expression_projector COMMAND hms_midi_expression_projector_test)

    add_executable(hms_pre_record_session_config_test tests/pre_record_session_config_test.cpp)
    target_include_directories(hms_pre_record_session_config_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_pre_record_session_config_test PRIVATE cxx_std_17)
    set_target_properties(hms_pre_record_session_config_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_pre_record_session_config COMMAND hms_pre_record_session_config_test)

    add_executable(hms_pre_record_session_engine_test
        tests/pre_record_session_engine_test.cpp
        src/core/PreRecordSessionEngine.cpp
        src/core/PerformanceQuantizer.cpp)
    target_include_directories(hms_pre_record_session_engine_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_pre_record_session_engine_test PRIVATE cxx_std_17)
    set_target_properties(hms_pre_record_session_engine_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_pre_record_session_engine COMMAND hms_pre_record_session_engine_test)

    add_executable(hms_performance_event_queue_test tests/performance_event_queue_test.cpp)
    target_include_directories(hms_performance_event_queue_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_performance_event_queue_test PRIVATE cxx_std_17)
    set_target_properties(hms_performance_event_queue_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    target_link_libraries(hms_performance_event_queue_test PRIVATE Threads::Threads)
    add_test(NAME hms_performance_event_queue COMMAND hms_performance_event_queue_test)

    add_executable(hms_performance_capture_worker_test
        tests/performance_capture_worker_test.cpp)
    target_include_directories(hms_performance_capture_worker_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_performance_capture_worker_test PRIVATE cxx_std_17)
    target_link_libraries(hms_performance_capture_worker_test PRIVATE hms_performance_capture)
    set_target_properties(hms_performance_capture_worker_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_performance_capture_worker COMMAND hms_performance_capture_worker_test)

    add_executable(hms_performance_quantizer_test
        tests/performance_quantizer_test.cpp
        src/core/PerformanceQuantizer.cpp)
    target_include_directories(hms_performance_quantizer_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_performance_quantizer_test PRIVATE cxx_std_17)
    set_target_properties(hms_performance_quantizer_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_performance_quantizer COMMAND hms_performance_quantizer_test)

    add_executable(hms_performance_take_midi_export_worker_test
        tests/performance_take_midi_export_worker_test.cpp)
    target_link_libraries(hms_performance_take_midi_export_worker_test PRIVATE hms_midi_export)
    target_compile_features(hms_performance_take_midi_export_worker_test PRIVATE cxx_std_17)
    set_target_properties(hms_performance_take_midi_export_worker_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_performance_take_midi_export_worker COMMAND hms_performance_take_midi_export_worker_test)

    add_executable(hms_standard_midi_file_writer_test
        tests/standard_midi_file_writer_test.cpp
        src/core/StandardMidiFileWriter.cpp)
    target_include_directories(hms_standard_midi_file_writer_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_standard_midi_file_writer_test PRIVATE cxx_std_17)
    set_target_properties(hms_standard_midi_file_writer_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_standard_midi_file_writer COMMAND hms_standard_midi_file_writer_test)

    add_executable(hms_multi_instrument_arrangement_test
        tests/multi_instrument_arrangement_test.cpp
        src/core/MidiExpressionProjector.cpp)
    target_include_directories(hms_multi_instrument_arrangement_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_multi_instrument_arrangement_test PRIVATE cxx_std_17)
    set_target_properties(hms_multi_instrument_arrangement_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_multi_instrument_arrangement COMMAND hms_multi_instrument_arrangement_test)

    add_executable(hms_counter_melody_generator_test
        tests/counter_melody_generator_test.cpp)
    target_include_directories(hms_counter_melody_generator_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_counter_melody_generator_test PRIVATE cxx_std_17)
    set_target_properties(hms_counter_melody_generator_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_counter_melody_generator COMMAND hms_counter_melody_generator_test)

    add_executable(hms_harmony_progression_generator_test
        tests/harmony_progression_generator_test.cpp)
    target_include_directories(hms_harmony_progression_generator_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_harmony_progression_generator_test PRIVATE cxx_std_17)
    set_target_properties(hms_harmony_progression_generator_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_harmony_progression_generator COMMAND hms_harmony_progression_generator_test)

    add_executable(hms_maqam_midi_transformer_test
        tests/maqam_midi_transformer_test.cpp)
    target_include_directories(hms_maqam_midi_transformer_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_maqam_midi_transformer_test PRIVATE cxx_std_17)
    set_target_properties(hms_maqam_midi_transformer_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_maqam_midi_transformer COMMAND hms_maqam_midi_transformer_test)

    add_executable(hms_composition_variation_engine_test
        tests/composition_variation_engine_test.cpp)
    target_include_directories(hms_composition_variation_engine_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_composition_variation_engine_test PRIVATE cxx_std_17)
    set_target_properties(hms_composition_variation_engine_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_composition_variation_engine COMMAND hms_composition_variation_engine_test)

    add_executable(hms_universal_midi_composition_pipeline_test
        tests/universal_midi_composition_pipeline_test.cpp)
    target_include_directories(hms_universal_midi_composition_pipeline_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(hms_universal_midi_composition_pipeline_test PRIVATE hms_midi_export)
    target_compile_features(hms_universal_midi_composition_pipeline_test PRIVATE cxx_std_17)
    set_target_properties(hms_universal_midi_composition_pipeline_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_universal_midi_composition_pipeline COMMAND hms_universal_midi_composition_pipeline_test)

    add_executable(hms_standard_midi_file_reader_test
        tests/standard_midi_file_reader_test.cpp)
    target_link_libraries(hms_standard_midi_file_reader_test PRIVATE hms_midi_export)
    target_compile_features(hms_standard_midi_file_reader_test PRIVATE cxx_std_17)
    set_target_properties(hms_standard_midi_file_reader_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_standard_midi_file_reader COMMAND hms_standard_midi_file_reader_test)

    add_executable(hms_midi_import_composition_workflow_test
        tests/midi_import_composition_workflow_test.cpp)
    target_link_libraries(hms_midi_import_composition_workflow_test PRIVATE hms_midi_export)
    target_compile_features(hms_midi_import_composition_workflow_test PRIVATE cxx_std_17)
    set_target_properties(hms_midi_import_composition_workflow_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_midi_import_composition_workflow COMMAND hms_midi_import_composition_workflow_test)

    add_executable(hms_instrument_profile_catalog_test tests/instrument_profile_catalog_test.cpp)
    target_include_directories(hms_instrument_profile_catalog_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_instrument_profile_catalog_test PRIVATE cxx_std_17)
    set_target_properties(hms_instrument_profile_catalog_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_instrument_profile_catalog COMMAND hms_instrument_profile_catalog_test)

    add_executable(hms_instrument_profile_test tests/instrument_profile_test.cpp)
    target_include_directories(hms_instrument_profile_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_compile_features(hms_instrument_profile_test PRIVATE cxx_std_17)
    set_target_properties(hms_instrument_profile_test PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_instrument_profile COMMAND hms_instrument_profile_test)

    add_executable(hms_maqam_interpreter_test tests/maqam_interpreter_test.cpp)
    target_link_libraries(hms_maqam_interpreter_test PRIVATE hms_maqam_interpreter)
    target_compile_features(hms_maqam_interpreter_test PRIVATE cxx_std_17)
    set_target_properties(hms_maqam_interpreter_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_maqam_interpreter_synthetic COMMAND hms_maqam_interpreter_test)

    add_executable(hms_pitch_tracker_test tests/pitch_tracker_test.cpp)
    target_link_libraries(hms_pitch_tracker_test PRIVATE hms_pitch_tracker)
    target_compile_features(hms_pitch_tracker_test PRIVATE cxx_std_17)
    set_target_properties(hms_pitch_tracker_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    add_test(NAME hms_live_pitch_tracker_synthetic COMMAND hms_pitch_tracker_test)
endif()

option(HMS_BUILD_VST3 "Build the native HUMMING MIDI STUDIO VST3 plug-in" ON)
if(HMS_BUILD_VST3)
    include(FetchContent)
    set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
    if(WIN32)
        set(SMTG_ENABLE_VSTGUI_SUPPORT ON CACHE BOOL "" FORCE)
    else()
        set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
    endif()
    FetchContent_Declare(vst3sdk
        GIT_REPOSITORY https://github.com/steinbergmedia/vst3sdk.git
        GIT_TAG 3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96
        GIT_SUBMODULES_RECURSE TRUE
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(vst3sdk)
    set(SDK_ROOT ${vst3sdk_SOURCE_DIR})
    set(public_sdk_SOURCE_DIR ${vst3sdk_SOURCE_DIR}/public.sdk)
    set(pluginterfaces_SOURCE_DIR ${vst3sdk_SOURCE_DIR}/pluginterfaces)
    add_subdirectory(src/vst3)
    if(BUILD_TESTING)
        add_executable(hms_vst3_processor_event_test
            tests/vst3_processor_event_test.cpp src/vst3/HmsProcessor.cpp
            ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/hosting/eventlist.cpp
            ${vst3sdk_SOURCE_DIR}/public.sdk/source/vst/hosting/parameterchanges.cpp)
        target_include_directories(hms_vst3_processor_event_test PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/vst3 ${vst3sdk_SOURCE_DIR}
            ${vst3sdk_SOURCE_DIR}/public.sdk ${vst3sdk_SOURCE_DIR}/pluginterfaces)
        target_link_libraries(hms_vst3_processor_event_test PRIVATE sdk hms_pitch_tracker hms_maqam_interpreter hms_virtual_midi_output hms_performance_capture hms_midi_export)
        target_compile_features(hms_vst3_processor_event_test PRIVATE cxx_std_17)
        set_target_properties(hms_vst3_processor_event_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
        add_test(NAME hms_vst3_processor_midi_event_integration COMMAND hms_vst3_processor_event_test)
    endif()
endif()

add_executable(hms_toolchain_probe src/toolchain_probe.cpp)
target_compile_features(hms_toolchain_probe PRIVATE cxx_std_17)
set_target_properties(hms_toolchain_probe PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
if(MSVC)
    target_compile_options(hms_toolchain_probe PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_toolchain_probe PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(hms_yin_experiment experiments/yin_baseline/src/yin.cpp experiments/yin_baseline/src/wav_reader.cpp)
target_include_directories(hms_yin_experiment PUBLIC experiments/yin_baseline/include)
target_compile_features(hms_yin_experiment PUBLIC cxx_std_17)
set_target_properties(hms_yin_experiment PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
if(MSVC)
    target_compile_options(hms_yin_experiment PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_yin_experiment PRIVATE -Wall -Wextra -Wpedantic)
endif()
add_executable(hms_yin_probe experiments/yin_baseline/src/yin_probe.cpp)
target_link_libraries(hms_yin_probe PRIVATE hms_yin_experiment)
target_compile_features(hms_yin_probe PRIVATE cxx_std_17)
set_target_properties(hms_yin_probe PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
if(MSVC)
    target_compile_options(hms_yin_probe PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_yin_probe PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(hms_umem_experiment experiments/umem_core/src/umem.cpp)
target_include_directories(hms_umem_experiment PUBLIC experiments/umem_core/include)
target_compile_features(hms_umem_experiment PUBLIC cxx_std_17)
set_target_properties(hms_umem_experiment PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
if(MSVC)
    target_compile_options(hms_umem_experiment PRIVATE /W4 /permissive-)
else()
    target_compile_options(hms_umem_experiment PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
    add_executable(hms_yin_experiment_test experiments/yin_baseline/tests/yin_test.cpp)
    target_link_libraries(hms_yin_experiment_test PRIVATE hms_yin_experiment)
    target_compile_features(hms_yin_experiment_test PRIVATE cxx_std_17)
    set_target_properties(hms_yin_experiment_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    if(MSVC)
        target_compile_options(hms_yin_experiment_test PRIVATE /W4 /permissive-)
    else()
        target_compile_options(hms_yin_experiment_test PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME hms_yin_synthetic_baseline COMMAND hms_yin_experiment_test)

    add_executable(hms_umem_experiment_test experiments/umem_core/tests/umem_test.cpp)
    target_link_libraries(hms_umem_experiment_test PRIVATE hms_umem_experiment)
    target_compile_features(hms_umem_experiment_test PRIVATE cxx_std_17)
    set_target_properties(hms_umem_experiment_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    if(MSVC)
        target_compile_options(hms_umem_experiment_test PRIVATE /W4 /permissive-)
    else()
        target_compile_options(hms_umem_experiment_test PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_executable(hms_toolchain_test tests/toolchain_test.cpp)
    target_compile_features(hms_toolchain_test PRIVATE cxx_std_17)
    set_target_properties(hms_toolchain_test PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    if(MSVC)
        target_compile_options(hms_toolchain_test PRIVATE /W4 /permissive-)
    else()
        target_compile_options(hms_toolchain_test PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME hms_cpp17_contract COMMAND hms_toolchain_test)
endif()

if(BUILD_TESTING)
    # Most native tests use assert() for their checks. Release configurations
    # define NDEBUG by default, so explicitly undefine it for every test target
    # to ensure CI executes the assertions on both MSVC and GCC/Clang.
    get_property(HMS_DIRECTORY_TARGETS DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    foreach(HMS_TARGET IN LISTS HMS_DIRECTORY_TARGETS)
        if(HMS_TARGET MATCHES "_test$")
            if(MSVC)
                target_compile_options(${HMS_TARGET} PRIVATE /UNDEBUG)
            else()
                target_compile_options(${HMS_TARGET} PRIVATE -UNDEBUG)
            endif()
        endif()
    endforeach()
endif()
