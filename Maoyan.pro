QT       += core gui widgets multimedia network sql
CONFIG   += c++17
DEFINES  += QT_DEPRECATED_WARNINGS
SOURCES  += \
    main.cpp \
    mainwindow.cpp \
    rtmp_pusher.cpp \
    rtmp_puller.cpp \
    ../Camera/videocapture.cpp \
    sensorwatcher.cpp \
    facereco.cpp \
    cloudmsgclient.cpp \
    powermanager.cpp
HEADERS  += \
    mainwindow.h \
    rtmp_pusher.h \
    rtmp_puller.h \
    config.h \
    ../Camera/videocapture.h \
    sensorwatcher.h \
    facereco.h \
    cloudmsgclient.h \
    powermanager.h
INCLUDEPATH += /home/whw/qt_project/Camera
LIBS += -lavformat -lavcodec -lavutil -lswscale -lswresample -lv4l2 -lasound -lpthread
