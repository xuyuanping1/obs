cmake_minimum_required(VERSION 3.20)
project(obs_face_camera VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(libobs REQUIRED)

add_library(obs-face-camera MODULE
  src/plugin-main.cpp
  src/face-filter.cpp
)

target_include_directories(obs-face-camera PRIVATE ${LIBOBS_INCLUDE_DIR})
target_link_libraries(obs-face-camera PRIVATE libobs)

set_target_properties(obs-face-camera PROPERTIES
  PREFIX ""
  OUTPUT_NAME "obs-face-camera"
)

if(WIN32)
  target_compile_definitions(obs-face-camera PRIVATE _CRT_SECURE_NO_WARNINGS)
elseif(APPLE)
  set_target_properties(obs-face-camera PROPERTIES BUNDLE FALSE)
endif()

install(TARGETS obs-face-camera LIBRARY DESTINATION "obs-plugins/64bit" RUNTIME DESTINATION "obs-plugins/64bit")
install(FILES data/locale/en-US.ini DESTINATION "data/obs-plugins/obs-face-camera/locale")
install(FILES data/locale/zh-CN.ini DESTINATION "data/obs-plugins/obs-face-camera/locale")
install(FILES data/obs-face-camera.effect DESTINATION "data/obs-plugins/obs-face-camera")
