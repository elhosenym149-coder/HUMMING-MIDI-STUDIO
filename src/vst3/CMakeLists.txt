set(HMS_VST3_SOURCES
    HmsProcessor.cpp
    HmsProcessor.h
    HmsController.cpp
    HmsController.h
    HmsIds.h
    HmsEntry.cpp
)

smtg_add_vst3plugin(hms_voice_to_midi SOURCES_LIST ${HMS_VST3_SOURCES})
smtg_target_configure_version_file(hms_voice_to_midi)

target_compile_features(hms_voice_to_midi PRIVATE cxx_std_17)
target_include_directories(hms_voice_to_midi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(hms_voice_to_midi PRIVATE sdk hms_pitch_tracker hms_maqam_interpreter hms_virtual_midi_output hms_performance_capture hms_midi_export)

if(WIN32)
    target_link_libraries(hms_voice_to_midi PRIVATE vstgui_support)
    target_compile_definitions(hms_voice_to_midi PRIVATE HMS_ENABLE_VSTGUI=1)
    smtg_target_add_plugin_resources(hms_voice_to_midi
        RESOURCES
            resources/hms.uidesc
    )
endif()

set_target_properties(hms_voice_to_midi PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
