TARGET = texpack
TEMPLATE = app

QT =

CONFIG += console debug c++14
CONFIG -= app_bundle

DEFINES += VERSION='\\"0.97\\"'
DEFINES += DOCTEST_CONFIG_DISABLE

INCLUDEPATH += . ../ext

SOURCES += \
	acfont.cpp \
	../ext/tinyxml2/tinyxml2.cpp \
	crop_border.cpp \
	fix_halo.cpp \
	ierror.cpp \
	iimage.cpp \
	interp.cpp \
	rectpack.cpp \
	texpack.cpp \
	vtrimmer.cpp \
	../ext/getopt/getopt.c \
	../ext/stb/stb_image.cpp \
	../ext/utils/convexhull.cpp \
	../ext/fort/fort.c

HEADERS += \
	acfont.h \
	../ext/tinyxml2/tinyxml2.h \
	crop_border.h \
	fix_halo.h \
	ierror.h \
	iimage.h \
	interp.h \
	rectpack.h \
	texpack.h \
	vtrimmer.h \
	../ext/getopt/getopt.h \
	../ext/stb/bitmap_image.h \
	../ext/stb/stb_image_resize.h \
	../ext/stb/stb_image_write.h \
	../ext/stb/stb_image.h \
	../ext/stb/stb_image++.h \
	../ext/fort/fort.h \
	../ext/fort/fort.hpp \
	../ext/utils/convexhull.h \
	../ext/doctest/doctest.h

include(../../config.pri)
