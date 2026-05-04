TEMPLATE = app
QT += widgets

SOURCES += main.cpp iconsview.cpp imageviewer.cpp pixelwidget.cpp
HEADERS += binary.h iconsview.h imageviewer.h pixelwidget.h
FORMS += imageviewer.ui
ICON = mondrine.icns

VERSION_MAJOR = 0
VERSION_MINOR = 12
BUILD_NUMBER  = $$system(git -C $$_PRO_FILE_PWD_ rev-list --count HEAD 2>/dev/null || echo 0)
VERSTR        = $${VERSION_MAJOR}.$${VERSION_MINOR}
DEFINES += APP_VERSION=\\\"$$VERSTR\\\" \
           APP_BUILD=\\\"$$BUILD_NUMBER\\\"

include(../config.pri)
