QT += core gui widgets network

CONFIG += c++11
TEMPLATE = app
TARGET = chatclient

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += ../common

SOURCES += \
    client_main.cpp \
    mainwindow.cpp \
    chatclient.cpp

HEADERS += \
    mainwindow.h \
    chatclient.h \
    ../common/chatprotocol.h
