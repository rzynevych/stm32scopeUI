add_library(qcustomplot STATIC
    qcustomplot.cpp qcustomplot.h
)

target_include_directories(qcustomplot PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(qcustomplot PRIVATE Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::PrintSupport)
