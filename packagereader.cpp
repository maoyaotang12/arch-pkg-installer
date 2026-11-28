#include "packagereader.h"
#include <QProcess>
#include <QRegularExpression>

PackageReader::PackageReader(QObject *parent) : QObject(parent)
{}

bool PackageReader::readLocalPackage(const QString &filePath, PackageInfo &outInfo)
{
    QProcess proc;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    proc.setProcessEnvironment(env);

    proc.start("pacman", QStringList() << "-Qip" << filePath);
    if(!proc.waitForFinished(8000))
    {
        qDebug() << "pacman -Qip 超时！";
        return false;
    }
    QString stdout = proc.readAllStandardOutput();
    QString stderr = proc.readAllStandardError();
    qDebug() << "==== stdout ====";
    qDebug() << stdout;
    qDebug() << "==== stderr ====";
    qDebug() << stderr;
    qDebug() << "exitCode:" << proc.exitCode();

    // 加上 Multiline 多行模式，^ $ 匹配每行开头结尾
    QRegularExpression reName(R"(^\s*Name\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reVer(R"(^\s*Version\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reDesc(R"(^\s*Description\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reArch(R"(^\s*Architecture\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reSize(R"(^\s*Installed Size\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reDep(R"(^\s*Depends On\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reConf(R"(^\s*Conflicts With\s*:\s*(.+)$)", QRegularExpression::MultilineOption);

    auto getVal = [&](QRegularExpression re)->QString{
        auto m = re.match(stdout);
        if(m.hasMatch()) return m.captured(1).trimmed();
        return "";
    };

    outInfo.name = getVal(reName);
    outInfo.version = getVal(reVer);
    outInfo.desc = getVal(reDesc);
    outInfo.arch = getVal(reArch);
    outInfo.size = getVal(reSize);

    QString depStr = getVal(reDep);
    if(!depStr.isEmpty() && depStr.compare("None", Qt::CaseInsensitive) != 0){
        QStringList ds = depStr.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        outInfo.depends = ds;
    }
    QString confStr = getVal(reConf);
    if(!confStr.isEmpty() && confStr.compare("None", Qt::CaseInsensitive) != 0){
        QStringList cs = confStr.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
        outInfo.conflicts = cs;
    }
    qDebug() << "解析出来的包名：" << outInfo.name;
    return !outInfo.name.isEmpty();
}



bool PackageReader::isPackageInstalled(const QString &pkgName)
{
    QProcess proc;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    proc.setProcessEnvironment(env);

    proc.start("pacman", QStringList() << "-Qi" << pkgName);
    proc.waitForFinished(1500);
    return proc.exitCode() == 0;
}


bool PackageReader::queryInstalledPackage(const QString &pkgName, PackageInfo &outInfo)
{
    QProcess proc;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    proc.setProcessEnvironment(env);

    proc.start("pacman", QStringList() << "-Qi" << pkgName);
    if(!proc.waitForFinished(3000)) return false;
    QString output = proc.readAllStandardOutput();

    QRegularExpression reName(R"(^\s*Name\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reVer(R"(^\s*Version\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reDesc(R"(^\s*Description\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reArch(R"(^\s*Architecture\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reSize(R"(^\s*Installed Size\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reDep(R"(^\s*Depends On\s*:\s*(.+)$)", QRegularExpression::MultilineOption);
    QRegularExpression reConf(R"(^\s*Conflicts With\s*:\s*(.+)$)", QRegularExpression::MultilineOption);

    auto getVal = [&](QRegularExpression re)->QString{
        auto m = re.match(output);
        if(m.hasMatch()) return m.captured(1).trimmed();
        return "";
    };
    outInfo.name = getVal(reName);
    outInfo.version = getVal(reVer);
    outInfo.desc = getVal(reDesc);
    outInfo.arch = getVal(reArch);
    outInfo.size = getVal(reSize);
    QString depStr = getVal(reDep);
    if(!depStr.isEmpty() && depStr != "None"){
        outInfo.depends = depStr.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    }
    QString confStr = getVal(reConf);
    if(!confStr.isEmpty() && confStr != "None"){
        outInfo.conflicts = confStr.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
    }
    return !outInfo.name.isEmpty();
}

int PackageReader::vercmp(const QString &vLocal, const QString &vSystem)
{
    QProcess proc;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    proc.setProcessEnvironment(env);

    proc.start("vercmp", QStringList() << vLocal << vSystem);
    if (!proc.waitForFinished(1500))
    {
        qDebug() << "vercmp 超时";
        return -2;
    }
    int code = proc.exitCode();
    qDebug() << "vercmp raw exit code:" << code;
    if (code == 1)
        return 1;   // vLocal > vSystem
        else if (code == 0)
            return 0;   // 相等
            else if (code == 2)
                return -1;  // vLocal < vSystem
                return -2;      // 出错/其他
}

