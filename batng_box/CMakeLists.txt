cmake_minimum_required(VERSION 3.21)

project(batng_box VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Qt6 6.2 REQUIRED COMPONENTS Core Gui Widgets Network Concurrent)

qt_standard_project_setup()

set(BBX_SOURCES
    src/main.cpp
    src/core/Aes.h
    src/core/Aes.cpp
    src/core/Crypto.h
    src/core/Crypto.cpp
    src/core/Translator.h
    src/core/Translator.cpp
    src/core/Mlp.h
    src/core/Mlp.cpp
    src/core/GitHubClient.h
    src/core/GitHubClient.cpp
    src/core/LocalAgent.h
    src/core/LocalAgent.cpp
    src/core/Updater.h
    src/core/Updater.cpp
    src/core/Settings.h
    src/core/Settings.cpp
    src/ui/Theme.h
    src/ui/Theme.cpp
    src/ui/Widgets.h
    src/ui/Widgets.cpp
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/ui/DesktopPet.h
    src/ui/DesktopPet.cpp
    src/ui/pages/CryptoPage.h
    src/ui/pages/CryptoPage.cpp
    src/ui/pages/TranslatePage.h
    src/ui/pages/TranslatePage.cpp
    src/ui/pages/AgentPage.h
    src/ui/pages/AgentPage.cpp
    src/ui/pages/GitHubPage.h
    src/ui/pages/GitHubPage.cpp
    src/ui/pages/TrainPage.h
    src/ui/pages/TrainPage.cpp
    src/ui/pages/SettingsPage.h
    src/ui/pages/SettingsPage.cpp
)

qt_add_executable(batng_box ${BBX_SOURCES})

qt_add_resources(batng_box "bbx_assets"
    PREFIX "/"
    BASE "resources"
    FILES
        resources/style/app.qss
        resources/dict/zh_en.json
        resources/icons/app-256.png
)

target_include_directories(batng_box PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(batng_box PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Network Qt6::Concurrent
)

if(MSVC)
    target_compile_options(batng_box PRIVATE /utf-8 /W3)
else()
    target_compile_options(batng_box PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

set_target_properties(batng_box PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "batng_box"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.batng.box"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_LONG_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_ICON_FILE "app.icns"
)

# ---------------------------------------------------------------- 安装 / 安装包
install(TARGETS batng_box
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION bin
)

if(APPLE)
    install(FILES resources/icons/app.icns DESTINATION "batng_box.app/Contents/Resources" OPTIONAL)
elseif(UNIX)
    install(FILES packaging/linux/batng-box.desktop DESTINATION share/applications)
    install(FILES resources/icons/app-256.png
            DESTINATION share/icons/hicolor/256x256/apps RENAME batng-box.png)
    install(FILES README.md LICENSE DESTINATION share/doc/batng_box)
endif()

set(CPACK_PACKAGE_NAME "batng_box")
set(CPACK_PACKAGE_VENDOR "batng")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "batng_box - 加密 / 翻译 / AI Agent / GitHub / 离线模型训练 工具箱")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "batng_box")
set(CPACK_PACKAGE_CONTACT "batng@example.com")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

if(WIN32)
    set(CPACK_GENERATOR "NSIS;ZIP")
    set(CPACK_NSIS_DISPLAY_NAME "batng_box")
    set(CPACK_NSIS_PACKAGE_NAME "batng_box")
    set(CPACK_NSIS_MUI_ICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/app.ico")
    set(CPACK_NSIS_MUI_UNIICON "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/app.ico")
    set(CPACK_NSIS_INSTALLED_ICON_NAME "bin\\\\batng_box.exe")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH OFF)
    set(CPACK_PACKAGE_EXECUTABLES "batng_box" "batng_box")
    set(CPACK_NSIS_MENU_LINKS "https://github.com" "batng_box 项目主页")
    set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com")
    set(CPACK_NSIS_HELP_LINK "https://github.com")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop;TGZ")
    set(CPACK_DMG_VOLUME_NAME "batng_box")
    set(CPACK_DMG_FORMAT "UDZO")
else()
    set(CPACK_GENERATOR "DEB;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "batng <batng@example.com>")
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6, libstdc++6, libqt6core6 (>= 6.2), libqt6gui6 (>= 6.2), libqt6widgets6 (>= 6.2), libqt6network6 (>= 6.2), libqt6concurrent6 (>= 6.2)")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
    set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CMAKE_CURRENT_SOURCE_DIR}/packaging/linux/postinst;${CMAKE_CURRENT_SOURCE_DIR}/packaging/linux/postrm")
endif()

include(CPack)

# macOS 兼容：Qt 官方二进制包的 WrapOpenGL 会引用新版 Xcode SDK 已移除的 AGL 框架，
# 这里把它从链接接口中剔除（本项目并不直接使用 AGL）。
if(APPLE AND TARGET WrapOpenGL::WrapOpenGL)
    get_target_property(_bbx_wrap_opengl_libs WrapOpenGL::WrapOpenGL INTERFACE_LINK_LIBRARIES)
    if(_bbx_wrap_opengl_libs)
        list(FILTER _bbx_wrap_opengl_libs EXCLUDE REGEX "AGL")
        set_target_properties(WrapOpenGL::WrapOpenGL
            PROPERTIES INTERFACE_LINK_LIBRARIES "${_bbx_wrap_opengl_libs}")
    endif()
endif()
