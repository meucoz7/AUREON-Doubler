cmake_minimum_required(VERSION 3.22)
project(Aureon VERSION 0.6.2)
set(CMAKE_CXX_STANDARD 17)
add_subdirectory(JUCE)
juce_add_plugin(Doubler COMPANY_NAME AUREON PLUGIN_MANUFACTURER_CODE Aure PLUGIN_CODE Adbl FORMATS VST3 PRODUCT_NAME "AUREON Doubler" VST3_CATEGORIES Fx Pitch Shift)
target_sources(Doubler PRIVATE Main.cpp)
target_compile_definitions(Doubler PUBLIC JUCE_USE_MP3AUDIOFORMAT=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Doubler PRIVATE juce::juce_audio_processors juce::juce_audio_formats)

add_executable(Preview Preview.cpp)
target_include_directories(Preview PRIVATE JUCE/modules)
target_compile_definitions(Preview PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_STANDALONE_APPLICATION=0)
target_link_libraries(Preview PRIVATE Doubler)



