cmake_minimum_required(VERSION 3.19)
project(WagonImpactSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

if(MINGW)
    set(CMAKE_CXX_FLAGS_DEBUG "-g1" CACHE STRING "" FORCE)
    set(CMAKE_C_FLAGS_DEBUG "-g1" CACHE STRING "" FORCE)

    add_link_options("-Wl,--no-keep-memory")
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets PrintSupport)

add_library(qcustomplot STATIC
    src/qcustomplot.cpp
    src/qcustomplot.h
)

target_link_libraries(qcustomplot PUBLIC Qt6::Core Qt6::Widgets Qt6::PrintSupport)

if(MINGW)
    target_compile_options(qcustomplot PRIVATE -g0 -O1 -Wa,-mbig-obj)
endif()

add_executable(WagonImpactSim
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.hpp
    src/physicssolver.cpp
    src/physicssolver.hpp
)


target_link_libraries(WagonImpactSim
    PRIVATE
        qcustomplot
        Qt6::Core
        Qt6::Widgets
        Qt6::PrintSupport
)

install(TARGETS WagonImpactSim
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET WagonImpactSim
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
