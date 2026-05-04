#include <cassert>
#include <cstring>
#include <unistd.h>
#include <math.h>
#include <errno.h>

#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <vector>
#include <list>
#include <fstream>
#include <string>
#include <algorithm>

using namespace std;

#include "binary.h"
#include "imageviewer.h"

#include <QPointer>
#include <QDebug>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QSettings>


/* Helper macros */
#define HEX__(n) 0x##n##LU
#define B8__(x) ((x&0x0000000FLU)?1:0) \
	+((x&0x000000F0LU)?2:0) \
	+((x&0x00000F00LU)?4:0) \
	+((x&0x0000F000LU)?8:0) \
	+((x&0x000F0000LU)?16:0) \
	+((x&0x00F00000LU)?32:0) \
	+((x&0x0F000000LU)?64:0) \
	+((x&0xF0000000LU)?128:0)

/* User macros */
#define B8(d) ((unsigned char)B8__(HEX__(d)))
#define B16(dmsb,dlsb) (((unsigned short)B8(dmsb)<<8) + B8(dlsb))
#define B32(dmsb,db2,db3,dlsb) (((unsigned long)B8(dmsb)<<24) \
	+ ((unsigned long)B8(db2)<<16) \
	+ ((unsigned long)B8(db3)<<8) \
	+ B8(dlsb))

void panic(const char *msg) {
	fprintf(stderr, "panic: %s\n", msg);
	exit(-1);
}

int main( int argc, char *argv[] ) {

    QApplication app(argc, argv);

    QSettings settings;

    QString catalog = argc > 1 ? argv[1] : "";
    if (catalog.isEmpty()) {
        QString path = settings.value("lastPath", QDir::homePath()).toString();
        catalog = QFileDialog::getOpenFileName(nullptr, "Open catalog", path, "Catalog files (*.cat);;All files (*.*)");
        if (!catalog.isEmpty())
            settings.setValue("lastPath", QFileInfo(catalog).absolutePath());
    }

    QPointer<ImageViewer> win(new ImageViewer);
    if (!catalog.isEmpty())
        win->loadCat(catalog);
    win->show();
    return win->exec();
}
