TEMPLATE = subdirs
CONFIG += ordered
SUBDIRS += \
    texpack \
    texpack-viewer

texpack.file = texpack/texpack.pro
texpack-viewer.file = texpack-viewer/texpack-viewer.pro
