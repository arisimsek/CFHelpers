project(Experiment)

file(GLOB_RECURSE ${PROJECT_NAME}_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
)

add_executable(${PROJECT_NAME} WIN32 ${${PROJECT_NAME}_SRC})
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_link_libraries(${PROJECT_NAME} 
    PRIVATE 
        user32      # 用户界面相关（窗口、消息等）
        gdi32       # 图形设备接口
        kernel32    # 核心系统功能
)
