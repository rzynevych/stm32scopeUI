add_library(qcustomplot STATIC
    qcustomplot.cpp qcustomplot.h
)

target_include_directories(qcustomplot PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(qcustomplot PUBLIC QCUSTOMPLOT_USE_OPENGL)

target_link_libraries(qcustomplot PRIVATE Qt${QT_VERSION_MAJOR}::Core Qt6::OpenGL opengl32 Qt6::OpenGLWidgets Qt${QT_VERSION_MAJOR}::PrintSupport)
