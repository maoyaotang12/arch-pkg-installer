#include "pacmanprocess.h"
#include <QRegularExpression>

PacmanProcess::PacmanProcess(QObject *parent) : QObject(parent)
{
    m_proc = new QProcess(this);
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &PacmanProcess::onReadStdOut);
    connect(m_proc, &QProcess::readyReadStandardError, this, &PacmanProcess::onReadStdErr);
    connect(m_proc, &QProcess::finished, this, &PacmanProcess::onProcFinished);
}

void PacmanProcess::installPackage(const QString &pkgPath)
{
    // pkexec paru -U 自动补依赖！这个就是gdebi核心能力
    QStringList args = {"paru", "-U", "--noconfirm", pkgPath};
    m_proc->start("pkexec", args);
    emit logOut("=== 开始安装（paru后端，自动拉取依赖）：" + pkgPath);
}

void PacmanProcess::installPackagePurePacman(const QString &pkgPath)
{
    QStringList args = {"pacman", "-U", "--noconfirm", pkgPath};
    m_proc->start("pkexec", args);
    emit logOut("=== 开始安装（原生pacman，不会自动补依赖）：" + pkgPath);
}

void PacmanProcess::removePackage(const QString &pkgName)
{
    // pacman -Rns 递归卸载，清理不需要的依赖
    QStringList args = {"pacman", "-Rns", "--noconfirm", pkgName};
    m_proc->start("pkexec", args);
    emit logOut("=== 开始卸载包：" + pkgName);
}

bool PacmanProcess::isRunning()
{
    return m_proc->state() == QProcess::Running;
}

void PacmanProcess::stop()
{
    if(isRunning()) m_proc->kill();
}

void PacmanProcess::onReadStdOut()
{
    QString out = m_proc->readAllStandardOutput();
    emit logOut(out);
}

void PacmanProcess::onReadStdErr()
{
    QString err = m_proc->readAllStandardError();
    emit logOut("[ERROR] " + err);
}

void PacmanProcess::onProcFinished(int code, QProcess::ExitStatus st)
{
    emit logOut(QString("==== 操作结束，退出码：%1 ====").arg(code));
    emit finished(code == 0, code);
}
