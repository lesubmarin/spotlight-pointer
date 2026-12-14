cmake_minimum_required(VERSION 3.21)
project(spotlight-pointer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(spotlight-pointer WIN32
    src/main.cpp
    src/Controller.cpp
    src/Overlay.cpp
    src/Hotkeys.h
)
target_link_libraries(spotlight-pointer PRIVATE Qt6::Widgets)

if(WIN32)
    target_sources(spotlight-pointer PRIVATE src/Hotkeys_win.cpp)
    target_link_libraries(spotlight-pointer PRIVATE user32)
else()
    find_package(X11 REQUIRED)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(XCB REQUIRED IMPORTED_TARGET xcb)
    target_sources(spotlight-pointer PRIVATE src/Hotkeys_x11.cpp)
    target_link_libraries(spotlight-pointer PRIVATE X11::X11 PkgConfig::XCB)
endif()

include(GNUInstallDirs)
install(TARGETS spotlight-pointer RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

set(CPACK_PACKAGE_CONTACT "spotlight-pointer")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
include(CPack)
