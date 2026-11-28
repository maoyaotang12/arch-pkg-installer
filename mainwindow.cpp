#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QListWidgetItem>
#include <QColor>
#include <QProcess>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>

MainWindow::MainWindow(QWidget *parent)
: QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setAcceptDrops(true);
    // ===== 新增状态栏标签 =====
    m_statusLabelBar = new QLabel("空闲");
    ui->statusbar->addWidget(m_statusLabelBar);
    // ========== 窗口大小，模仿gdebi ==========
    this->setMinimumSize(380, 320);
    this->resize(400, 340);
    this->setWindowTitle("Arch软件系列安装器 1.0");

    m_pacProc = new PacmanProcess(this);
    connect(m_pacProc, &PacmanProcess::logOut, this, &MainWindow::onLog);
    connect(m_pacProc, &PacmanProcess::finished, this, &MainWindow::onOpFinished);

    connect(ui->btnOpen, &QPushButton::clicked, this, &MainWindow::onOpenFile);
    connect(ui->btnAction, &QPushButton::clicked, this, &MainWindow::onActionBtnClicked);
    connect(ui->btnReinstall, &QPushButton::clicked, this, &MainWindow::onReinstallBtnClicked);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::loadPackage(const QString &filePath)
{
    PackageInfo info;
    if(!m_reader.readLocalPackage(filePath, info)){
        QMessageBox::warning(this,"错误","不是合法的pkg.tar.zst包");
        return;
    }
    m_currentPkg = info;
    m_currentPkgFile = filePath;
    m_isInstalled = m_reader.isPackageInstalled(info.name);

    // 顶部包名
    ui->labelPkgName->setText(QString("%1 (%2)").arg(info.name).arg(info.version));
    refreshStatus();
    fillDetailTab();
    fillFileList();
    ui->tabWidget->setCurrentIndex(0);
}

void MainWindow::refreshStatus()
{
    bool allDepOk = true;
    for(auto &dep : m_currentPkg.depends){
        if(!m_reader.isPackageInstalled(dep)){
            allDepOk = false;
            break;
        }
    }

    if(m_isInstalled)
    {
        PackageInfo installedInfo;
        bool qOk = m_reader.queryInstalledPackage(m_currentPkg.name, installedInfo);
        qDebug() << "==== Debug ====";
        qDebug() << "pkgName:" << m_currentPkg.name;
        qDebug() << "localVer:" << m_currentPkg.version;
        qDebug() << "queryInstalled ok:" << qOk;
        qDebug() << "installedVer:" << installedInfo.version;
        int cmp = -2;
        if(qOk)
        {
            bool isGitPkg = m_currentPkg.name.endsWith("-git");
            if (isGitPkg)
            {
                qDebug() << "使用字符串对比模式(git包)";
                if (m_currentPkg.version > installedInfo.version)
                    cmp = 1;
                else if (m_currentPkg.version < installedInfo.version)
                    cmp = -1;
                else
                    cmp = 0;
            }
            else
            {
                qDebug() << "使用vercmp模式(普通包)";
                cmp = PackageReader::vercmp(m_currentPkg.version, installedInfo.version);
            }
        }
        qDebug() << "vercmp result:" << cmp;
        qDebug() << "================";

        if(qOk)
        {
            if(cmp == 1)
            {
                ui->statusLabel->setText("✅ 本地包版本更高，可以升级");
                ui->statusLabel->setStyleSheet("color:green;");
                ui->btnAction->setText("升级软件包");
                ui->btnReinstall->setEnabled(true);
            }
            else if(cmp == 0)
            {
                if(m_currentPkg.version != installedInfo.version)
                {
                    ui->statusLabel->setText("ℹ pacman判定版本相同，但hash不同，可重装");
                    ui->statusLabel->setStyleSheet("color:#0088bb;");
                    ui->btnAction->setText("重装软件包");
                }
                else
                {
                    ui->statusLabel->setText("✅ 该软件包已经安装（版本相同）");
                    ui->statusLabel->setStyleSheet("color:green;");
                    ui->btnAction->setText("移除软件包");
                }
                ui->btnReinstall->setEnabled(true);
            }
            else if(cmp == -1)
            {
                ui->statusLabel->setText("⚠️ 本地包版本更低，将降级安装");
                ui->statusLabel->setStyleSheet("color:#cc2222;");
                ui->btnAction->setText("降级安装");
                ui->btnReinstall->setEnabled(true);
            }
            else
            {
                ui->statusLabel->setText("✅ 该软件包已经安装");
                ui->statusLabel->setStyleSheet("color:green;");
                ui->btnAction->setText("移除软件包");
                ui->btnReinstall->setEnabled(true);
            }
        }
        else
        {
            ui->statusLabel->setText("✅ 该软件包已经安装");
            ui->statusLabel->setStyleSheet("color:green;");
            ui->btnAction->setText("移除软件包");
            ui->btnReinstall->setEnabled(true);
        }
    }
    else if(allDepOk)
    {
        ui->statusLabel->setText("✅ 所有依赖已满足");
        ui->statusLabel->setStyleSheet("color:green;");
        ui->btnAction->setText("安装软件包");
        ui->btnReinstall->setEnabled(false);
    }
    else
    {
        ui->statusLabel->setText("⚠️ 需要安装额外依赖");
        ui->statusLabel->setStyleSheet("color:#cc8800;");
        ui->btnAction->setText("安装软件包");
        ui->btnReinstall->setEnabled(false);
    }
}

void MainWindow::fillDetailTab()
{
    // 描述tab
    QString descText = QString(
        "名称：%1\n版本：%2\n架构：%3\n大小：%4\n描述：%5")
    .arg(m_currentPkg.name)
    .arg(m_currentPkg.version)
    .arg(m_currentPkg.arch)
    .arg(m_currentPkg.size)
    .arg(m_currentPkg.desc);
    ui->txtDesc->setPlainText(descText);

    // 详情tab（依赖列表）
    ui->tableDetail->clear();
    ui->tableDetail->setRowCount(m_currentPkg.depends.size());
    ui->tableDetail->setColumnCount(2);
    ui->tableDetail->setHorizontalHeaderLabels({"依赖包","状态"});
    int r = 0;
    for(auto &dep : m_currentPkg.depends){
        QString stat = m_reader.isPackageInstalled(dep) ? "✅ 已安装" : "⚠️ 需要安装";
        ui->tableDetail->setItem(r,0, new QTableWidgetItem(dep));
        ui->tableDetail->setItem(r,1, new QTableWidgetItem(stat));
        r++;
    }
    ui->tableDetail->resizeColumnsToContents();
}

void MainWindow::fillFileList()
{
    QProcess p;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    p.setProcessEnvironment(env);

    p.start("pacman", QStringList() << "-Qpl" << m_currentPkgFile);
    p.waitForFinished();
    QString out = p.readAllStandardOutput();
    ui->treeFiles->clear();
    auto lines = out.split("\n", Qt::SkipEmptyParts);
    for(auto &line : lines){
        new QTreeWidgetItem(ui->treeFiles, QStringList()<<line);
    }
}

void MainWindow::onOpenFile()
{
    QString f = QFileDialog::getOpenFileName(this,
                                             "打开Arch软件包",
                                             ".",
                                             "Arch Package (*.pkg.tar *.pkg.tar.zst *.pkg.tar.xz *.pkg.tar.gz)");
    if(!f.isEmpty()) loadPackage(f);
}

void MainWindow::onActionBtnClicked()
{
    if(m_currentPkgFile.isEmpty()){
        QMessageBox::information(this,"提示","先打开pkg.tar.zst包");
        return;
    }
    if(m_pacProc->isRunning()){
        QMessageBox::warning(this,"忙碌","正在执行操作，请等待");
        return;
    }
    if(m_isInstalled)
    {
        PackageInfo installedInfo;
        bool qOk = m_reader.queryInstalledPackage(m_currentPkg.name, installedInfo);
        int cmp = -2;
        if(qOk)
        {
            bool isGitPkg = m_currentPkg.name.endsWith("-git");
            if (isGitPkg)
            {
                if (m_currentPkg.version > installedInfo.version)
                    cmp = 1;
                else if (m_currentPkg.version < installedInfo.version)
                    cmp = -1;
                else
                    cmp = 0;
            }
            else
            {
                cmp = PackageReader::vercmp(m_currentPkg.version, installedInfo.version);
            }
        }

        if(cmp == 1)
        {
            // 升级
            auto ret = QMessageBox::question(this,"确认升级",
                                             QString("确定升级 %1 ：\n已安装版本：%2\n本地包版本：%3")
                                             .arg(m_currentPkg.name).arg(installedInfo.version).arg(m_currentPkg.version));
            if(ret == QMessageBox::Yes)
            {
                m_pacProc->installPackage(m_currentPkgFile);
            }
        }
        else if(cmp == -1)
        {
            // 降级
            auto ret = QMessageBox::question(this,"确认降级",
                                             QString("⚠️ 降级有风险！\n确定降级 %1 ：\n已安装版本：%2\n本地包版本：%3")
                                             .arg(m_currentPkg.name).arg(installedInfo.version).arg(m_currentPkg.version));
            if(ret == QMessageBox::Yes)
            {
                m_pacProc->installPackage(m_currentPkgFile);
            }
        }
        else
        {
            if(m_currentPkg.version != installedInfo.version)
            {
                // pacman判定版本相等，但版本串不一样（git包hash不同）→重装
                auto ret = QMessageBox::question(this,"确认重装",
                                                 QString("确定重装 %1 ：\n已安装版本：%2\n本地包版本：%3")
                                                 .arg(m_currentPkg.name).arg(installedInfo.version).arg(m_currentPkg.version));
                if(ret == QMessageBox::Yes)
                {
                    m_pacProc->installPackage(m_currentPkgFile);
                }
            }
            else
            {
                // 版本字符串完全一致 → 卸载
                auto ret = QMessageBox::question(this,"确认卸载","确定卸载 "+m_currentPkg.name+"？");
                if(ret == QMessageBox::Yes)
                {
                    m_pacProc->removePackage(m_currentPkg.name);
                }
            }
        }
    }
    else
    {
        auto ret = QMessageBox::question(this,"确认安装",
                                         QString("确定要安装 %1 吗？").arg(m_currentPkg.name));
        if(ret == QMessageBox::Yes)
        {
            m_pacProc->installPackage(m_currentPkgFile);
        }
    }
}

void MainWindow::onLog(const QString &txt)
{
    ui->txtOutput->append(txt);
}

void MainWindow::onOpFinished(bool ok, int code)
{
    if(ok){
        QMessageBox::information(this,"完成","操作成功");
    }else{
        QMessageBox::critical(this,"失败","操作出错，查看输出标签页");
    }
    // 重新刷新包状态
    loadPackage(m_currentPkgFile);
}

void MainWindow::onReinstallBtnClicked()
{
    if(m_currentPkgFile.isEmpty())
        return;
    if(m_pacProc->isRunning())
    {
        QMessageBox::warning(this,"提示","正在执行任务，请等待完成！");
        return;
    }
    auto ret = QMessageBox::question(this,"确认重新安装",
                                     QString("确定要重新安装 %1 吗？").arg(m_currentPkg.name));
    if(ret != QMessageBox::Yes)
        return;

    // 重装和安装命令一样：paru -U
    m_pacProc->installPackage(m_currentPkgFile);
}

void MainWindow::setBusy()
{
    m_statusLabelBar->setText("正在执行操作，请稍候...");
    m_statusLabelBar->setStyleSheet("color:#d47500;");
}

void MainWindow::setIdle()
{
    m_statusLabelBar->setText("空闲");
    m_statusLabelBar->setStyleSheet("color:black;");
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls() && event->mimeData()->urls().size() == 1)
    {
        QString path = event->mimeData()->urls().first().toLocalFile();
        // 支持你对话框里的全部后缀
        if (path.endsWith(".pkg.tar.zst")
            || path.endsWith(".pkg.tar.xz")
            || path.endsWith(".pkg.tar.gz")
            || path.endsWith(".pkg.tar"))
        {
            event->acceptProposedAction();
            return;
        }
    }
    event->ignore();
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const QMimeData *mime = event->mimeData();
    if (!mime->hasUrls() || mime->urls().size() != 1)
    {
        event->ignore();
        return;
    }
    QString filePath = mime->urls().first().toLocalFile();
    if (filePath.endsWith(".pkg.tar.zst")
        || filePath.endsWith(".pkg.tar.xz")
        || filePath.endsWith(".pkg.tar.gz")
        || filePath.endsWith(".pkg.tar"))
    {
        loadPackage(filePath);
        event->acceptProposedAction();
        return;
    }
    event->ignore();
}
