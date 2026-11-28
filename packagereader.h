#ifndef PACKAGEREADER_H
#define PACKAGEREADER_H

#include <QObject>
#include <QString>
#include <QStringList>

struct PackageInfo{
    QString name;
    QString version;
    QString desc;
    QString arch;
    QString size;
    QStringList depends;    // 依赖
    QStringList conflicts;  // 冲突包
    QStringList provides;
};

class PackageReader : public QObject
{
    Q_OBJECT
public:
    explicit PackageReader(QObject *parent = nullptr);
    // 读取本地pkg.tar.zst
    bool readLocalPackage(const QString &filePath, PackageInfo &outInfo);
    // 查询系统已安装包信息
    bool queryInstalledPackage(const QString &pkgName, PackageInfo &outInfo);
    // 检查某个包是否已经安装
    bool isPackageInstalled(const QString &pkgName);
    static int vercmp(const QString &vLocal, const QString &vSystem);
};

#endif // PACKAGEREADER_H
