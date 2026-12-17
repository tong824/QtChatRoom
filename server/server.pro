QT += core gui network widgets

TARGET = ChatServer
TEMPLATE = app
CONFIG += c++17
DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    serverwindow.cpp \
    tcpserver.cpp \
    clientworker.cpp

HEADERS += \
    serverwindow.h \
    tcpserver.h \
    clientworker.h
