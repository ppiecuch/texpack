TEMPLATE = app
QT += widgets

SOURCES += main.cpp iconsview.cpp imageviewer.cpp pixelwidget.cpp
HEADERS += binary.h iconsview.h imageviewer.h pixelwidget.h
FORMS += imageviewer.ui
ICON = mondrine.icns

VERSION_MAJOR = 0
VERSION_MINOR = 11
BUILD_NUMBER  = $$system(git -C $$_PRO_FILE_PWD_ rev-list --count HEAD 2>/dev/null || echo 0)
DEFINES += APP_VERSION=\\\"$$VERSION_MAJOR.$$VERSION_MINOR\\\" \
           APP_BUILD=\\\"$$BUILD_NUMBER\\\"

include(../config.pri)
