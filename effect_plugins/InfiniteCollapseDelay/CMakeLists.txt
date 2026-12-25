juce_add_plugin(InfiniteCollapseDelay
    VERSION 0.1.0
    COMPANY_NAME "Melancholy Dolphin"
    BUNDLE_ID com.melancholydolphin.infinitecollapsedelay
    PLUGIN_MANUFACTURER_CODE Mdph
    PLUGIN_CODE IcDy
    PRODUCT_NAME "Infinite Collapse Delay"
    FORMATS VST3
    VST3_CATEGORIES Fx Delay
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(CollapseArtwork NAMESPACE EclipseArt HEADER_NAME Eclipse.h SOURCES Assets/Eclipse.png)
target_sources(InfiniteCollapseDelay PRIVATE Source/Processor.cpp Source/Editor.cpp Source/Engine.h Source/Parameters.h)
target_compile_features(InfiniteCollapseDelay PRIVATE cxx_std_20)
target_compile_definitions(InfiniteCollapseDelay PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(InfiniteCollapseDelay PRIVATE CollapseArtwork juce::juce_audio_processors juce::juce_audio_formats
    PUBLIC juce::juce_recommended_config_flags)

add_executable(CollapseChecks EXCLUDE_FROM_ALL Tests/Checks.cpp)
target_compile_features(CollapseChecks PRIVATE cxx_std_20)
target_link_libraries(CollapseChecks PRIVATE InfiniteCollapseDelay)
target_include_directories(CollapseChecks PRIVATE $<TARGET_PROPERTY:InfiniteCollapseDelay,INCLUDE_DIRECTORIES>)
target_compile_definitions(CollapseChecks PRIVATE $<TARGET_PROPERTY:InfiniteCollapseDelay,COMPILE_DEFINITIONS>)

juce_add_console_app(CollapseHost VERSION 0.1.0 PRODUCT_NAME "CollapseHost")
set_target_properties(CollapseHost PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(CollapseHost PRIVATE Tests/Host.cpp)
target_compile_features(CollapseHost PRIVATE cxx_std_20)
target_compile_definitions(CollapseHost PRIVATE JUCE_PLUGINHOST_VST3=1
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(CollapseHost PRIVATE juce::juce_audio_processors juce::juce_audio_formats
    juce::juce_recommended_config_flags)
if(MSVC)
    target_compile_options(InfiniteCollapseDelay PRIVATE /MP8 /utf-8)
    target_compile_options(CollapseChecks PRIVATE /utf-8)
    target_compile_options(CollapseHost PRIVATE /MP8 /utf-8)
endif()
