TARGET = texpack-tests
TEMPLATE = app

QT =

CONFIG += console debug c++14
CONFIG -= app_bundle

# DOCTEST_CONFIG_DISABLE is absent: TEST_CASE blocks compile in.
# runner.cpp defines DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN for the test main().
DEFINES += TESTS_DATA_DIR='\\"$$PWD/data\\"'

VPATH += ../src
INCLUDEPATH += ../src ../ext

SOURCES += \
	acfont.cpp \
	blur_border.cpp \
	gentool_common.cpp \
	gentool_noise.cpp \
	gentool_voronoi.cpp \
	../ext/tinyxml2/tinyxml2.cpp \
	crop_border.cpp \
	fix_halo.cpp \
	hull_mesh.cpp \
	ierror.cpp \
	iimage.cpp \
	interp.cpp \
	rectpack.cpp \
	texpack.cpp \
	vtrimmer.cpp \
	runner.cpp \
	../ext/getopt/getopt.c \
	../ext/stb/stb_image.cpp \
	../ext/utils/convexhull.cpp \
	../ext/fort/fort.c

HEADERS += \
	acfont.h \
	blur_border.h \
	gentool.h \
	gentool_common.h \
	../ext/tinyxml2/tinyxml2.h \
	crop_border.h \
	fix_halo.h \
	hull_mesh.h \
	ierror.h \
	iimage.h \
	interp.h \
	rectpack.h \
	texpack.h \
	version.h \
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

# 'make check' builds the test binary and runs it.
check.depends = all
check.commands = $$DESTDIR/$$TARGET
QMAKE_EXTRA_TARGETS += check

include(../../config.pri)
