TEMPLATE = subdirs
CONFIG += ordered

SUBDIRS += \
    chatserver \
    chatclient

chatserver.file = chatserver/chatserver.pro
chatclient.file = chatclient/chatclient.pro

DISTFILES += \
    README.md \
    run-demo.ps1 \
    start-chatroom.cmd
