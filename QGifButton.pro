CONFIG      += plugin debug_and_release
TARGET      = $$qtLibraryTarget(QGifButtonPlugin)
TEMPLATE    = lib

QT          += widgets designer

HEADERS     = qgifbuttonplugin.h \
    qgifbuttontaskmenu.h
SOURCES     = qgifbuttonplugin.cpp \
    qgifbuttontaskmenu.cpp
LIBS        += -L.

target.path = $$[QT_INSTALL_PLUGINS]/designer
INSTALLS    += target

include(qgifbutton.pri)   # здесь же подключается icons.qrc