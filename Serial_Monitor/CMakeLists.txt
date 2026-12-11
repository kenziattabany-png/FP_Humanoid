
cmake_minimum_required(VERSION 3.19)

project(Serial_Monitor LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Widgets
    SerialPort
)

qt_standard_project_setup()

qt_add_executable(Serial_Monitor
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

target_link_libraries(Serial_Monitor PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::SerialPort
)

install(TARGETS Serial_Monitor
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Serial_Monitor
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})
