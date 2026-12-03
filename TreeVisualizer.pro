QT += widgets
CONFIG += c++17

TEMPLATE = app
TARGET = TreeVisualizer

SOURCES += \
    src/main.cpp \
    src/AvlTree.cpp \
    src/RedBlackTree.cpp \
    src/Treap.cpp \
    src/SplayTree.cpp \
    src/BTree.cpp \
    src/TreeCanvas.cpp \
    src/MainWindow.cpp

HEADERS += \
    src/AbstractTree.h \
    src/AvlTree.h \
    src/RedBlackTree.h \
    src/Treap.h \
    src/SplayTree.h \
    src/BTree.h \
    src/TreeCanvas.h \
    src/MainWindow.h
