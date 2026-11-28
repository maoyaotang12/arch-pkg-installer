#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "packagereader.h"
#include "pacmanprocess.h"
#include <QLabel>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void loadPackage(const QString &filePath);

private slots:
    void onOpenFile();
    void onActionBtnClicked();
    void onReinstallBtnClicked();
    void onLog(const QString &txt);
    void onOpFinished(bool ok, int code);

private:
    Ui::MainWindow *ui;
    PackageReader m_reader;
    PacmanProcess *m_pacProc;
    PackageInfo m_currentPkg;
    QString m_currentPkgFile;
    bool m_isInstalled = false;
    QLabel *m_statusLabelBar;

    void refreshStatus();
    void fillDetailTab();
    void fillFileList();
    void setBusy();
    void setIdle();
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void loadPkg(const QString &path);
};
#endif // MAINWINDOW_H
