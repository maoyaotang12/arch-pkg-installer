#ifndef PACMANPROCESS_H
#define PACMANPROCESS_H

#include <QObject>
#include <QProcess>

class PacmanProcess : public QObject
{
    Q_OBJECT
public:
    explicit PacmanProcess(QObject *parent = nullptr);

    // 安装本地包（paru -U，自动补依赖，对标gdebi）
    void installPackage(const QString &pkgPath);
    // 卸载包
    void removePackage(const QString &pkgName);
    // 原生pacman -U（不自动补依赖）
    void installPackagePurePacman(const QString &pkgPath);
    bool isRunning();
    void stop();

signals:
    void logOut(const QString &line);
    void finished(bool ok, int exitCode);

private slots:
    void onReadStdOut();
    void onReadStdErr();
    void onProcFinished(int code, QProcess::ExitStatus st);

private:
    QProcess *m_proc;
};

#endif // PACMANPROCESS_H
