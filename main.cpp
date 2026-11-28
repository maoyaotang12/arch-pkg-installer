#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;

    // 支持命令行传包文件：archgdebi xxx.pkg.tar.zst
    if(argc >=2){
        QString pkgPath = argv[1];
        w.loadPackage(pkgPath);
    }
    w.show();
    return a.exec();
}
