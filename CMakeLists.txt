cmake_minimum_required(VERSION 3.16)

project(TreeVisualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(TreeVisualizer
    src/main.cpp
    src/AbstractTree.h
    src/AvlTree.h
    src/AvlTree.cpp
    src/RedBlackTree.h
    src/RedBlackTree.cpp
    src/Treap.h
    src/Treap.cpp
    src/SplayTree.h
    src/SplayTree.cpp
    src/BTree.h
    src/BTree.cpp
    src/TreeCanvas.h
    src/TreeCanvas.cpp
    src/MainWindow.h
    src/MainWindow.cpp
)

target_link_libraries(TreeVisualizer PRIVATE Qt6::Widgets)
