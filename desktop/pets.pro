QT += widgets
CONFIG += c++17
TARGET = vibepets
SOURCES = main.cpp
RESOURCES = pets.qrc
msvc:QMAKE_CXXFLAGS += /utf-8
