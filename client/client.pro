QT += core gui network widgets

TARGET = ChatClient
TEMPLATE = app
CONFIG += c++17
DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    clientwindow.cpp \
    chatclient.cpp

HEADERS += \
    clientwindow.h \
    chatclient.h
