QT += core gui widgets network

CONFIG += c++11
TEMPLATE = app
TARGET = chatserver

DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += ../common

SOURCES += \
    server_main.cpp \
    mainwindow.cpp \
    chatserver.cpp \
    clientworker.cpp

HEADERS += \
    mainwindow.h \
    chatserver.h \
    clientworker.h \
    ../common/chatprotocol.h
