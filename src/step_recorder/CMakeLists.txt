project(StepRecorder)

file(GLOB_RECURSE ${PROJECT_NAME}_SRC CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
    ${CMAKE_SOURCE_DIR}/includes/Debug.cpp
    ${CMAKE_SOURCE_DIR}/includes/Hotkey.cpp
)

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_executable(${PROJECT_NAME} ${${PROJECT_NAME}_SRC})
else()
    # win32 application
    add_executable(${PROJECT_NAME} WIN32 ${${PROJECT_NAME}_SRC})
    # hide terminal window
    target_link_options(${PROJECT_NAME} PRIVATE "/ENTRY:mainCRTStartup")
endif()

COPY_FONTS(${PROJECT_NAME})
COPY_HID_DRIVER(${PROJECT_NAME})
RUN_AS_ADMIN(${PROJECT_NAME})
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# utils
target_link_libraries(${PROJECT_NAME} PRIVATE utils::static)

# imgui
target_link_libraries(${PROJECT_NAME} PRIVATE imgui)
