QT += widgets
CONFIG += c++17
TARGET = vibepets
SOURCES = main.cpp
RESOURCES = pets.qrc
msvc:QMAKE_CXXFLAGS += /utf-8
HEADERS += editor.h
QT += svg
RESOURCES += editor.qrc
isEmpty(PET_VERSION): PET_VERSION = $$system(bash "$$PWD/scripts/version.sh")
isEmpty(PET_VERSION): error(Cannot determine VibePets version)
DEFINES += VIBEPETS_VERSION=\\\"$$PET_VERSION\\\"
