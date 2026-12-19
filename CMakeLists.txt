cmake_minimum_required(VERSION 3.25)

project(NanoBoy LANGUAGES C CXX)

find_package(SDL2 REQUIRED)
find_package(zstd REQUIRED)

message("CMAKE_BUILD_TYPE: ${CMAKE_BUILD_TYPE}")
message("CMAKE_C_COMPILER: ${CMAKE_C_COMPILER}")
message("CMAKE_CXX_COMPILER: ${CMAKE_CXX_COMPILER}")

add_executable(NanoBoy)

target_compile_options(NanoBoy PRIVATE -Wall -Wextra)

set_target_properties(
    NanoBoy
    PROPERTIES

    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON

    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS ON
)

get_property(c_standard TARGET NanoBoy PROPERTY C_STANDARD)
message("C_STANDARD: ${c_standard}")

get_property(c_standard_required TARGET NanoBoy PROPERTY C_STANDARD_REQUIRED)
message("C_STANDARD_REQUIRED: ${c_standard_required}")

get_property(c_extensions TARGET NanoBoy PROPERTY C_EXTENSIONS)
message("C_EXTENSIONS: ${c_extensions}")

get_property(cxx_standard TARGET NanoBoy PROPERTY CXX_STANDARD)
message("CXX_STANDARD: ${cxx_standard}")

get_property(cxx_standard_required TARGET NanoBoy PROPERTY CXX_STANDARD_REQUIRED)
message("CXX_STANDARD_REQUIRED: ${cxx_standard_required}")

get_property(cxx_extensions TARGET NanoBoy PROPERTY CXX_EXTENSIONS)
message("CXX_EXTENSIONS: ${cxx_extensions}")

target_sources(
    NanoBoy
    PRIVATE

    gb/debugger/breakpoint_manager.c
    gb/debugger/disassembler.c
    gb/debugger/event_manager.c
    gb/debugger/memory_type.c
    gb/debugger/registers_label.c

    gb/mappers/mbc1.c
    gb/mappers/mbc2.c
    gb/mappers/mbc3.c
    gb/mappers/mbc5.c
    gb/mappers/mbc6.c
    gb/mappers/mbc7.c
    gb/mappers/mmm01.c
    gb/mappers/huc1.c
    
    gb/apu.c
    gb/boot.c
    gb/cartridge.c
    gb/cpu.c
    gb/dma.c
    gb/gb.c
    gb/infrared.c
    gb/interrupt.c
    gb/joypad.c
    gb/memory.c
    gb/palette.c
    gb/ppu.c
    gb/printer.c
    gb/rewind.c
    gb/savestate.c
    gb/serial.c
    gb/timer.c
)

target_sources(
    NanoBoy
    PRIVATE

    gba/debugger/breakpoint_manager.c
    gba/debugger/disassembler.c
    gba/debugger/memory_type.c
    
    gba/apu.c
    gba/arm.c
    gba/boot.c
    gba/cartridge.c
    gba/cpu.c
    gba/dma.c
    gba/eeprom.c
    gba/flash.c
    gba/gba.c
    gba/interrupt.c
    gba/keypad.c
    gba/memory.c
    gba/multiplication.c
    gba/ppu.c
    gba/schedule.c
    gba/prefetch.c
    gba/serial.c
    gba/thumb.c
    gba/timer.c
)

target_sources(
    NanoBoy
    PRIVATE

    common/common.c
    
    third_party/blip_buf/blip_buf.c
    
    third_party/cJSON/cJSON.c

    third_party/stb_image_write/stb_image_write.c
    
    third_party/imgui/imgui_demo.cpp
    third_party/imgui/imgui_draw.cpp
    third_party/imgui/imgui_impl_sdl2.cpp
    third_party/imgui/imgui_impl_sdlrenderer2.cpp
    third_party/imgui/imgui_tables.cpp
    third_party/imgui/imgui_widgets.cpp
    third_party/imgui/imgui.cpp
)

target_sources(
    NanoBoy
    PRIVATE

    gui/assets/assets.cpp
    
    gui/boot_settings/boot_settings.cpp
    
    gui/console/gb.cpp
    gui/console/gba.cpp
    
    gui/debug/gb/debugger.cpp
    gui/debug/gb/event_viewer.cpp
    gui/debug/gb/memory_viewer.cpp
    gui/debug/gb/object_viewer.cpp
    gui/debug/gb/palette_viewer.cpp
    gui/debug/gb/register_viewer.cpp
    gui/debug/gb/tile_viewer.cpp
    gui/debug/gb/tilemap_viewer.cpp
    gui/debug/gb/wave_form.cpp

    gui/debug/gba/debugger.cpp
    gui/debug/gba/memory_viewer.cpp
    gui/debug/gba/palette_panel.cpp
    gui/debug/gba/palette_viewer.cpp
    gui/debug/gba/tilemap_viewer.cpp
    gui/debug/gba/wave_form.cpp

    gui/debug/memory_viewer_base.cpp
    
    gui/dmg_palette/dmg_palette.cpp
    
    gui/file_dialog/file_base_dialog.cpp
    gui/file_dialog/file_save_dialog.cpp
    gui/file_dialog/file_selector_dialog.cpp

    gui/input_settings/input_settings.cpp

    gui/nanoboy/nanoboy.cpp

    gui/notification_manager/notification_manager.cpp
    
    gui/rewind_settings/rewind_settings.cpp
    
    gui/savestate/savestate.cpp
    
    gui/screen/screen.cpp
    
    gui/shortcut_settings/shortcut_settings.cpp

    gui/tools/gb/cheats.cpp
    gui/tools/gb/printer.cpp
    
    gui/utils/utils.cpp
)

target_sources(
    NanoBoy
    PRIVATE
    main.cpp
)

target_include_directories(
    NanoBoy
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)


if(WIN32)
    target_sources(
        NanoBoy
        PRIVATE
        packaging/windows/resource.rc
    )

    target_link_libraries(NanoBoy PRIVATE SDL2::SDL2main)
    target_link_options(NanoBoy PRIVATE $<$<CONFIG:Release>:-mwindows>)

    set(WINDOWS_DISTRIBUTION_DIR ${CMAKE_CURRENT_SOURCE_DIR}/dist/windows)
    set(WINDOWS_DISTRIBUTION_BASENAME NanoBoy-windows-x86_64)
    set(WINDOWS_DISTRIBUTION_TEMP_FILE ${WINDOWS_DISTRIBUTION_DIR}/${WINDOWS_DISTRIBUTION_BASENAME})
    set(WINDOWS_DISTRIBUTION_FILE ${WINDOWS_DISTRIBUTION_DIR}/${WINDOWS_DISTRIBUTION_BASENAME}.zip)

    add_custom_target(
        GenerateDistWindowsDirectory
        COMMAND
            ${CMAKE_COMMAND} -E make_directory ${WINDOWS_DISTRIBUTION_DIR}
        COMMENT
            "GenerateDistWindowsDirectory"
        WORKING_DIRECTORY
            ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_custom_target(
        WindowsPackage
        COMMAND
            ${CMAKE_COMMAND} -E make_directory ${WINDOWS_DISTRIBUTION_TEMP_FILE}
        COMMAND
            ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:NanoBoy> ${WINDOWS_DISTRIBUTION_TEMP_FILE}
        COMMAND
            ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:NanoBoy> ${WINDOWS_DISTRIBUTION_TEMP_FILE}
        COMMAND
            ${CMAKE_COMMAND} -E tar cv ${WINDOWS_DISTRIBUTION_FILE} --format=zip ${WINDOWS_DISTRIBUTION_TEMP_FILE}
        COMMAND
            ${CMAKE_COMMAND} -E rm -rf ${WINDOWS_DISTRIBUTION_TEMP_FILE}
        COMMAND_EXPAND_LISTS
        COMMENT
            "WindowsPackage"
        WORKING_DIRECTORY
            ${WINDOWS_DISTRIBUTION_DIR}
        DEPENDS
            NanoBoy GenerateDistWindowsDirectory
    )

else()

    set(LINUX_DISTRIBUTION_DIR ${CMAKE_CURRENT_SOURCE_DIR}/dist/linux)

    add_custom_target(
        GenerateDistLinuxDirectory
        COMMAND
            ${CMAKE_COMMAND} -E make_directory ${LINUX_DISTRIBUTION_DIR}
        COMMENT
            "GenerateDistLinuxDirectory"
        WORKING_DIRECTORY
            ${CMAKE_CURRENT_SOURCE_DIR}
    )

    add_custom_target(
        LinuxPackage
        COMMAND
            ${CMAKE_CURRENT_SOURCE_DIR}/tools/linuxdeploy-x86_64.AppImage
            --appdir NanoBoy.AppDir
            --executable $<TARGET_FILE:NanoBoy>
            --icon-file ${CMAKE_CURRENT_SOURCE_DIR}/packaging/linux/NanoBoyIcon.png
            --desktop-file ${CMAKE_CURRENT_SOURCE_DIR}/packaging/linux/NanoBoy.desktop
            --output appimage
        COMMAND
            ${CMAKE_COMMAND} -E rm -rf NanoBoy.AppDir
        COMMENT
            "LinuxPackage"
        WORKING_DIRECTORY
            ${LINUX_DISTRIBUTION_DIR}
        DEPENDS
            NanoBoy GenerateDistLinuxDirectory
    )
endif()

target_link_libraries(NanoBoy PRIVATE SDL2::SDL2)

target_link_libraries(NanoBoy PRIVATE zstd::libzstd_shared)


set(CMAKE_C_FLAGS_RELEASE "-O2 -g -fno-omit-frame-pointer -DNDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O2 -g -fno-omit-frame-pointer -DNDEBUG")