QT += widgets
CONFIG += c++17
TEMPLATE = app
TARGET = AircraftWar

SOURCES += main.cpp \
           game.cpp \
           gamewidget.cpp
HEADERS += game.h \
           gamewidget.h
FORMS += gamewidget.ui options.ui feedback.ui
RESOURCES += resources.qrc
DISTFILES += README.txt

msvc: QMAKE_CXXFLAGS += /utf-8
