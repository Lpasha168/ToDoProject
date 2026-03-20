cmake_minimum_required(VERSION 3.10)
project(TodoClient)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED Widgets)

add_executable(todo_client
    main.cpp
    MainWindow.cpp
    NetworkManager.cpp
    MainWindow.h
    NetworkManager.h
)

target_compile_definitions(todo_client PRIVATE ASIO_STANDALONE)
target_include_directories(todo_client PRIVATE ../asio)
target_link_libraries(todo_client Qt6::Widgets ws2_32)

if(WIN32)
    set_target_properties(todo_client PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
