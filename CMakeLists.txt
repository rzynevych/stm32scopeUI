cmake_minimum_required(VERSION 3.16)

project(stm32scopeUI VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets PrintSupport SerialPort)
find_package(OpenGL REQUIRED)

add_subdirectory(thirdparty/qcustomplot)

set(PROJECT_SOURCES
    main.cpp
    SamplingDeviceProtocol.h
    SamplingDevice.h SamplingDevice.cpp
    OscilloscopeCore.h OscilloscopeCore.cpp
    MainWindow.h MainWindow.cpp MainWindow.ui
)

if(WIN32)
    set(RESOURCE_FILES "${CMAKE_CURRENT_SOURCE_DIR}/resources.rc")
endif()

qt_add_executable(stm32scopeUI
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
    resources.qrc
    ${RESOURCE_FILES}
)

target_link_libraries(stm32scopeUI PRIVATE
    Qt6::Widgets
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    Qt6::PrintSupport
    Qt6::SerialPort
    OpenGL::GL
    qcustomplot
)

if(Qt6_VERSION VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.stm32scopeUI)
endif()
if(APPLE)
    set_target_properties(stm32scopeUI PROPERTIES
        ${BUNDLE_ID_OPTION}
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
        MACOSX_BUNDLE TRUE
    )
elseif(WIN32)
    set_target_properties(stm32scopeUI PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

include(GNUInstallDirs)
install(TARGETS stm32scopeUI
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

qt_finalize_executable(stm32scopeUI)
