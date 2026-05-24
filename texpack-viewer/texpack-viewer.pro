TEMPLATE = app
QT += widgets

SOURCES += main.cpp iconsview.cpp imageviewer.cpp pixelwidget.cpp
HEADERS += binary.h iconsview.h imageviewer.h pixelwidget.h
FORMS += imageviewer.ui
RESOURCES += resources.qrc
ICON = mondrine.icns

VERSION_MAJOR = 0
VERSION_MINOR = 13
BUILD_NUMBER  = 34
VERSTR        = $${VERSION_MAJOR}.$${VERSION_MINOR}
DEFINES += APP_VERSION=\\\"$$VERSTR\\\" \
           APP_BUILD=\\\"$$BUILD_NUMBER\\\"

include(../config.pri)
