TARGET = texpack
TEMPLATE = app

QT =

CONFIG += console debug c++14
CONFIG -= app_bundle

DEFINES += DOCTEST_CONFIG_DISABLE

INCLUDEPATH += . ../ext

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

# Man page PDF generation: 'make man_pdf'
MANDIR = $$PWD/../man
man_pdf.commands = xmlto pdf -o $$MANDIR $$MANDIR/texpack.1.xml 2>/dev/null || \
    (xmlto man -o $$MANDIR $$MANDIR/texpack.1.xml && \
     groff -mandoc -Tpdf $$MANDIR/texpack.1 > $$MANDIR/texpack.pdf)
QMAKE_EXTRA_TARGETS += man_pdf

include(../../config.pri)
