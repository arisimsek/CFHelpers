project(utils)

add_library(${PROJECT_NAME} STATIC Utils.h Utils.cpp)
add_library(${PROJECT_NAME}::static ALIAS ${PROJECT_NAME})
target_include_directories(${PROJECT_NAME} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

# leptonica
find_package(leptonica CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} INTERFACE leptonica)

# Tesseract
find_package(Tesseract CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} INTERFACE Tesseract::libtesseract)
target_compile_definitions(${PROJECT_NAME} INTERFACE DISABLED_LEGACY_ENGINE)

# DirectXTK
find_package(directxtk CONFIG REQUIRED)
target_link_libraries(${PROJECT_NAME} PRIVATE Microsoft::DirectXTK)
