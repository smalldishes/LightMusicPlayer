#include "MainWidget.h"
#include "ui_mainWidget.h"
#include "MusicListDialog.h"
#include "myqss.h"
#include <QPainter>
#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QDesktopServices>
#include <QUrl>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QDropEvent>
#include <QInputDialog>
#include <QTime>
#include <QMediaMetaData>

MainWidget::MainWidget(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Widget)
{
    ui->setupUi(this);
    
    // 初始化
    init_UI();
    init_play();
    init_systemTrayIcon();
    init_sqlite();
    init_settings();
    init_musicList();
    init_actions();
    
    // 设置窗口无边框
    setWindowFlags(Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    
    // 启用拖放
    setAcceptDrops(true);
}

MainWidget::~MainWidget()
{
    delete ui;
}

void MainWidget::init_UI()
{
    // 应用 QSS 样式
    ui->btnPlay->setStyleSheet(PlayStyle());
    ui->volumeSlider->setValue(100);
    
    // 默认显示当前播放页面
    ui->stackedWidget->setCurrentIndex(0);
}

void MainWidget::init_play()
{
    player = new QMediaPlayer(this);
    playlist = new QMediaPlaylist(this);
    
    player->setPlaylist(playlist);
    player->setVolume(100);
    
    // 连接信号和槽
    connect(player, &QMediaPlayer::positionChanged, this, &MainWidget::updatePosition);
    connect(player, &QMediaPlayer::durationChanged, this, &MainWidget::updateDuration);
    connect(player, &QMediaPlayer::stateChanged, this, &MainWidget::updatePlayBtn);
    //connect(player, &QMediaPlayer::metaDataChanged, this, &MainWidget::updateInfo);
    
    // 进度条控制
    connect(ui->positionSlider, &QSlider::sliderMoved, this, &MainWidget::setPosition);
}

void MainWidget::updatePosition(qint64 position)
{
    ui->positionSlider->setValue(position);
    
    // 更新歌词显示
    qint64 duration = player->duration();
    if(duration > 0 && ui->stackedWidget->currentIndex() == 4)
    {
        // 获取当前歌曲的歌词
        int currentIdx = playlist->currentIndex();
        if(currentIdx >= 0 && currentIdx < (int)musiclist[0].music.size())
        {
            QString lyricFile = musiclist[0].music[currentIdx].getLyricFile();
            if(!lyricFile.isEmpty())
            {
                // 这里需要加载并显示歌词
                // ui->lyricWidget->show(position);
            }
        }
    }
}

void MainWidget::updateDuration(qint64 duration)
{
    ui->positionSlider->setRange(0, duration);
    ui->positionLabel->setText(QString("%1/%2")
        .arg(QTime(0,0,0).addMSecs((int)player->position()).toString("mm:ss"))
        .arg(QTime(0,0,0).addMSecs((int)duration).toString("mm:ss")));
}

void MainWidget::setPosition(int position)
{
    player->setPosition(position);
}

void MainWidget::updateInfo()
{
    QString title = player->metaData(QMediaMetaData::Title).toString();
    QString author = player->metaData(QMediaMetaData::Author).toString();
    
    if(!title.isEmpty())
        ui->infoLabel->setText(title + " - " + author);
    else
        ui->infoLabel->setText("KEEP CALM AND CARRY ON ...");
}

void MainWidget::updatePlayBtn()
{
    if(player->state() == QMediaPlayer::PlayingState)
        ui->btnPlay->setStyleSheet(PaseStyle());
    else
        ui->btnPlay->setStyleSheet(PlayStyle());
}

void MainWidget::init_systemTrayIcon()
{
    mySystemTray = new QSystemTrayIcon(this);
    mySystemTray->setIcon(QIcon(":/image/image/image/systemTrayIcon.png"));
    mySystemTray->setToolTip("LightMusicPlayer");
    
    // 创建托盘菜单
    QMenu *trayMenu = new QMenu(this);
    action_systemTray_play = trayMenu->addAction("播放/暂停");
    action_systemTray_playmode = trayMenu->addAction("播放模式");
    trayMenu->addSeparator();
    QAction *action_show = trayMenu->addAction("显示主窗口");
    QAction *action_quit = trayMenu->addAction("退出");
    
    mySystemTray->setContextMenu(trayMenu);
    mySystemTray->show();
    
    // 连接信号
    connect(mySystemTray, &QSystemTrayIcon::activated, 
            this, &MainWidget::systemTrayIcon_activated);
    connect(action_systemTray_play, &QAction::triggered, this, &MainWidget::on_btnPlay_clicked);
    connect(action_show, &QAction::triggered, this, [this](){ show(); });
    connect(action_quit, &QAction::triggered, this, &MainWidget::quitMusicPlayer);
}

void MainWidget::systemTrayIcon_activated(QSystemTrayIcon::ActivationReason reason)
{
    if(reason == QSystemTrayIcon::DoubleClick)
        show();
}

void MainWidget::quitMusicPlayer()
{
    player->stop();
    qApp->quit();
}

void MainWidget::init_sqlite()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("music.db");
    if(!db.open())
    {
        QMessageBox::warning(this, "数据库错误", "无法打开数据库");
    }
}

void MainWidget::init_settings()
{
    // 读取配置文件
    QSettings settings("NJU-TJL", "LightMusicPlayer");
    // 可以恢复上次的音量、播放位置等
}

void MainWidget::init_musicList()
{
    // 初始化默认歌单
    // 0: 当前播放列表
    // 1: 本地音乐
    // 2: 我喜欢
    MusicList playingList;
    playingList.setName("当前播放");
    playingList.setSQL(false);  // 临时列表，不存入数据库
    musiclist.push_back(playingList);
    
    MusicList localList;
    localList.setName("本地音乐");
    musiclist.push_back(localList);
    
    MusicList favorList;
    favorList.setName("我喜欢");
    musiclist.push_back(favorList);
    
    // 从数据库恢复歌单
    for(int i = 1; i < (int)musiclist.size(); i++)
    {
        musiclist[i].read_fromSQL();
    }
    
    // 刷新界面
    namelist_refresh();
}

void MainWidget::namelist_refresh()
{
    ui->nameListWidget->clear();
    for(int i = 3; i < (int)musiclist.size(); i++)
    {
        QListWidgetItem *item = new QListWidgetItem(musiclist[i].getName());
        item->setIcon(QIcon(":/image/image/image/music_list.png"));
        ui->nameListWidget->addItem(item);
    }
}

void MainWidget::musicListWidget_refresh()
{
    if(musiclist_index >= 3 && musiclist_index < (int)musiclist.size())
    {
        ui->musicListNameLabel->setText(musiclist[musiclist_index].getName());
        musiclist[musiclist_index].addToListWidget(ui->musicListWidget);
    }
}

void MainWidget::init_actions()
{
    // 初始化右键菜单
    menu_playlist = new QMenu(this);
    menu_playlist->addAction("移除歌曲", this, &MainWidget::playlist_removeMusic);
    menu_playlist->addAction("添加到我喜欢", this, &MainWidget::play_to_favor);
    
    menu_locallist = new QMenu(this);
    menu_locallist->addAction("添加到我喜欢", this, &MainWidget::local_to_favor);
    menu_locallist->addAction("添加到当前播放", this, &MainWidget::local_to_playlist);
    
    menu_favorlist = new QMenu(this);
    menu_favorlist->addAction("添加到当前播放", this, &MainWidget::favor_to_playlist);
    
    menu_namelist = new QMenu(this);
    menu_namelist->addAction("删除歌单", this, &MainWidget::namelist_delete);
    
    menu_musiclist = new QMenu(this);
    menu_musiclist->addAction("移除歌曲", this, &MainWidget::musiclist_removeMusic);
    menu_musiclist->addAction("添加到我喜欢", this, &MainWidget::musiclist_to_favor);
    menu_musiclist->addAction("添加到当前播放", this, &MainWidget::musiclist_to_playlist);
    
    menu_changeSkin = new QMenu(this);
    menu_changeSkin->addAction("默认背景", this, &MainWidget::background_to_default);
    menu_changeSkin->addAction("自定义背景", this, &MainWidget::background_setting);
}

// 鼠标事件实现窗口拖动
void MainWidget::mousePressEvent(QMouseEvent *event)
{
    if(event->button() == Qt::LeftButton)
    {
        offset = event->globalPos() - pos();
    }
}

void MainWidget::mouseMoveEvent(QMouseEvent *event)
{
    if(event->buttons() & Qt::LeftButton)
    {
        move(event->globalPos() - offset);
    }
}

void MainWidget::mouseReleaseEvent(QMouseEvent *event)
{
    Q_UNUSED(event);
}

void MainWidget::closeEvent(QCloseEvent *event)
{
    hide();
    mySystemTray->showMessage("提示", "音乐播放器已最小化到托盘", 
                              QSystemTrayIcon::Information, 2000);
    event->ignore();
}

void MainWidget::dragEnterEvent(QDragEnterEvent* event)
{
    if(event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void MainWidget::dropEvent(QDropEvent* event)
{
    QList<QUrl> urls = event->mimeData()->urls();
    if(urls.isEmpty())
        return;
    
    // 添加到本地音乐
    QList<QUrl> musicUrls;
    for(auto &url : urls)
    {
        QString file = url.toLocalFile();
        if(file.endsWith(".mp3") || file.endsWith(".wav") || file.endsWith(".flac"))
            musicUrls.append(url);
    }
    
    if(!musicUrls.isEmpty())
    {
        musiclist[1].addMusic(musicUrls);
        musiclist[1].addToListWidget(ui->localMusicWidget);
    }
}

void MainWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
}

// ==================== 槽函数实现 ====================

void MainWidget::on_btnPlay_clicked()
{
    if(player->state() == QMediaPlayer::PlayingState)
        player->pause();
    else
        player->play();
}

void MainWidget::on_btnNext_clicked()
{
    playlist->next();
}

void MainWidget::on_btnPre_clicked()
{
    playlist->previous();
}

void MainWidget::on_btnPlayMode_clicked()
{
    // 循环切换播放模式
    static int mode = 0;
    mode = (mode + 1) % 3;
    
    switch(mode)
    {
    case 0: // 列表循环
        playlist->setPlaybackMode(QMediaPlaylist::Loop);
        ui->btnPlayMode->setStyleSheet(LoopStyle());
        ui->btnPlayMode->setToolTip("列表循环");
        break;
    case 1: // 单曲循环
        playlist->setPlaybackMode(QMediaPlaylist::CurrentItemInLoop);
        ui->btnPlayMode->setStyleSheet(LoopOneStyle());
        ui->btnPlayMode->setToolTip("单曲循环");
        break;
    case 2: // 随机播放
        playlist->setPlaybackMode(QMediaPlaylist::Random);
        ui->btnPlayMode->setStyleSheet(RandomStyle());
        ui->btnPlayMode->setToolTip("随机播放");
        break;
    }
}

void MainWidget::on_btnAdd_clicked()
{
    QStringList files = QFileDialog::getOpenFileNames(this, "选择音乐文件", "",
                                                       "音乐文件 (*.mp3 *.wav *.flac *.wma)");
    if(files.isEmpty())
        return;
    
    QList<QUrl> urls;
    for(auto &file : files)
        urls.append(QUrl::fromLocalFile(file));
    
    // 添加到本地音乐
    musiclist[1].addMusic(urls);
    musiclist[1].addToListWidget(ui->localMusicWidget);
}

void MainWidget::on_btnVolume_clicked()
{
    if(player->volume() > 0)
    {
        player->setVolume(0);
        ui->volumeSlider->setValue(0);
    }
    else
    {
        player->setVolume(100);
        ui->volumeSlider->setValue(100);
    }
}

void MainWidget::on_volumeSlider_valueChanged(int value)
{
    player->setVolume(value);
}

void MainWidget::on_btnMin_clicked()
{
    showMinimized();
}

void MainWidget::on_btnQuit_clicked()
{
    quitMusicPlayer();
}

void MainWidget::on_btnCurMusic_clicked()
{
    ui->stackedWidget->setCurrentIndex(0);
}

void MainWidget::on_btnLocalMusic_clicked()
{
    ui->stackedWidget->setCurrentIndex(1);
}

void MainWidget::on_btnFavorMusic_clicked()
{
    ui->stackedWidget->setCurrentIndex(2);
}

void MainWidget::on_btnLyric_clicked()
{
    ui->stackedWidget->setCurrentIndex(4);
}

void MainWidget::on_playListWidget_doubleClicked(const QModelIndex &index)
{
    playlist->setCurrentIndex(index.row());
    player->play();
}

void MainWidget::on_localMusicWidget_doubleClicked(const QModelIndex &index)
{
    // 将本地音乐添加到播放列表并播放
    Music m = musiclist[1].getMusic(index.row());
    musiclist[0].addMusic(m);
    musiclist[0].addToPlayList(playlist);
    
    playlist->setCurrentIndex(playlist->mediaCount() - 1);
    player->play();
}

void MainWidget::on_favorMusicWidget_doubleClicked(const QModelIndex &index)
{
    Music m = musiclist[2].getMusic(index.row());
    musiclist[0].addMusic(m);
    musiclist[0].addToPlayList(playlist);
    
    playlist->setCurrentIndex(playlist->mediaCount() - 1);
    player->play();
}

void MainWidget::on_nameListWidget_doubleClicked(const QModelIndex &index)
{
    musiclist_index = index.row() + 3;
    ui->stackedWidget->setCurrentIndex(3);
    musicListWidget_refresh();
}

void MainWidget::on_musicListWidget_doubleClicked(const QModelIndex &index)
{
    if(musiclist_index >= 3)
    {
        Music m = musiclist[musiclist_index].getMusic(index.row());
        musiclist[0].addMusic(m);
        musiclist[0].addToPlayList(playlist);
        
        playlist->setCurrentIndex(playlist->mediaCount() - 1);
        player->play();
    }
}

void MainWidget::on_btnAddMusicList_clicked()
{
    bool ok;
    QString name = QInputDialog::getText(this, "新建歌单", "请输入歌单名称:",
                                         QLineEdit::Normal, "", &ok);
    if(ok && !name.isEmpty())
    {
        MusicList newList;
        newList.setName(name);
        musiclist.push_back(newList);
        namelist_refresh();
    }
}

void MainWidget::on_btnAddtoMusicList_clicked()
{
    if(musiclist_index < 3)
        return;
    
    // 从本地音乐选择添加到当前歌单
    MusicListDialog dialog(this);
    bool *selected = new bool[musiclist[1].music.size()];
    memset(selected, 0, sizeof(bool) * musiclist[1].music.size());
    
    dialog.setMusicList(musiclist[1], selected);
    
    if(dialog.exec() == QDialog::Accepted)
    {
        for(int i = 0; i < (int)musiclist[1].music.size(); i++)
        {
            if(selected[i])
                musiclist[musiclist_index].addMusic(musiclist[1].music[i]);
        }
        musicListWidget_refresh();
    }
    
    delete[] selected;
}

void MainWidget::on_btnAddtoFavor_clicked()
{
    // 从本地音乐选择添加到我喜欢
    MusicListDialog dialog(this);
    bool *selected = new bool[musiclist[1].music.size()];
    memset(selected, 0, sizeof(bool) * musiclist[1].music.size());
    
    dialog.setMusicList(musiclist[1], selected);
    
    if(dialog.exec() == QDialog::Accepted)
    {
        for(int i = 0; i < (int)musiclist[1].music.size(); i++)
        {
            if(selected[i])
                musiclist[2].addMusic(musiclist[1].music[i]);
        }
        musiclist[2].addToListWidget(ui->favorMusicWidget);
    }
    
    delete[] selected;
}

void MainWidget::on_btnClear_clicked()
{
    musiclist[0].clear();
    ui->playListWidget->clear();
    playlist->clear();
}

void MainWidget::on_btnClear_2_clicked()
{
    musiclist[1].clear();
    ui->localMusicWidget->clear();
}

void MainWidget::on_btnClear_3_clicked()
{
    musiclist[2].clear();
    ui->favorMusicWidget->clear();
}

void MainWidget::on_btnClear_4_clicked()
{
    if(musiclist_index >= 3)
    {
        musiclist[musiclist_index].clear();
        musicListWidget_refresh();
    }
}

void MainWidget::on_btnNeaten_clicked()
{
    // 整理当前播放列表（去重排序）
    // 注意：播放列表通常不需要整理
}

void MainWidget::on_btnNeaten_2_clicked()
{
    musiclist[1].neaten();
    musiclist[1].addToListWidget(ui->localMusicWidget);
}

void MainWidget::on_btnNeaten_3_clicked()
{
    if(musiclist_index >= 3)
    {
        musiclist[musiclist_index].neaten();
        musicListWidget_refresh();
    }
}

void MainWidget::on_btnSortSinger_clicked()
{
    musiclist[1].sort_by(AUTHOR);
    musiclist[1].addToListWidget(ui->localMusicWidget);
}

void MainWidget::on_btnSortTitle_clicked()
{
    musiclist[1].sort_by(TITLE);
    musiclist[1].addToListWidget(ui->localMusicWidget);
}

void MainWidget::on_btnSortDuration_clicked()
{
    musiclist[1].sort_by(DURATION);
    musiclist[1].addToListWidget(ui->localMusicWidget);
}

void MainWidget::on_btnSortSinger_2_clicked()
{
    musiclist[2].sort_by(AUTHOR);
    musiclist[2].addToListWidget(ui->favorMusicWidget);
}

void MainWidget::on_btnSortTitle_2_clicked()
{
    musiclist[2].sort_by(TITLE);
    musiclist[2].addToListWidget(ui->favorMusicWidget);
}

void MainWidget::on_btnSortDuration_2_clicked()
{
    musiclist[2].sort_by(DURATION);
    musiclist[2].addToListWidget(ui->favorMusicWidget);
}

void MainWidget::on_btnSortSinger_4_clicked()
{
    if(musiclist_index >= 3)
    {
        musiclist[musiclist_index].sort_by(AUTHOR);
        musicListWidget_refresh();
    }
}

void MainWidget::on_btnSortTitle_4_clicked()
{
    if(musiclist_index >= 3)
    {
        musiclist[musiclist_index].sort_by(TITLE);
        musicListWidget_refresh();
    }
}

void MainWidget::on_btnSortDuration_4_clicked()
{
    if(musiclist_index >= 3)
    {
        musiclist[musiclist_index].sort_by(DURATION);
        musicListWidget_refresh();
    }
}

void MainWidget::on_btnTitle_clicked()
{
    QMessageBox::about(this, "关于", 
        "LightMusicPlayer\n版本: 1.0\n作者: NJU-TJL\n\n一个简洁美观的音乐播放器");
}

void MainWidget::on_btnAbout_clicked()
{
    on_btnTitle_clicked();
}

void MainWidget::on_btnSkin_clicked()
{
    menu_changeSkin->exec(QCursor::pos());
}

void MainWidget::background_to_default()
{
    setStyleSheet("QWidget#Widget{"
                  "border-radius:10px;"
                  "border-image: url(:/image/image/background/default.jpg);"
                  "}");
}

void MainWidget::background_setting()
{
    QString file = QFileDialog::getOpenFileName(this, "选择背景图片", "",
                                                 "图片文件 (*.jpg *.png *.bmp)");
    if(!file.isEmpty())
    {
        QString style = QString("QWidget#Widget{"
                               "border-radius:10px;"
                               "border-image: url(%1);"
                               "}").arg(file);
        setStyleSheet(style);
    }
}

// 右键菜单相关
void MainWidget::on_playListWidget_customContextMenuRequested(const QPoint &pos)
{
    if(ui->playListWidget->currentRow() >= 0)
        menu_playlist->exec(QCursor::pos());
}

void MainWidget::on_localMusicWidget_customContextMenuRequested(const QPoint &pos)
{
    if(ui->localMusicWidget->currentRow() >= 0)
        menu_locallist->exec(QCursor::pos());
}

void MainWidget::on_favorMusicWidget_customContextMenuRequested(const QPoint &pos)
{
    if(ui->favorMusicWidget->currentRow() >= 0)
        menu_favorlist->exec(QCursor::pos());
}

void MainWidget::on_nameListWidget_customContextMenuRequested(const QPoint &pos)
{
    if(ui->nameListWidget->currentRow() >= 0)
        menu_namelist->exec(QCursor::pos());
}

void MainWidget::on_musicListWidget_customContextMenuRequested(const QPoint &pos)
{
    if(ui->musicListWidget->currentRow() >= 0)
        menu_musiclist->exec(QCursor::pos());
}

void MainWidget::playlist_removeMusic()
{
    int row = ui->playListWidget->currentRow();
    if(row >= 0)
    {
        musiclist[0].removeMusic(row);
        ui->playListWidget->takeItem(row);
        playlist->removeMedia(row);
    }
}

void MainWidget::play_to_favor()
{
    int row = ui->playListWidget->currentRow();
    if(row >= 0)
    {
        Music m = musiclist[0].getMusic(row);
        musiclist[2].addMusic(m);
        musiclist[2].addToListWidget(ui->favorMusicWidget);
    }
}

void MainWidget::local_to_favor()
{
    int row = ui->localMusicWidget->currentRow();
    if(row >= 0)
    {
        Music m = musiclist[1].getMusic(row);
        musiclist[2].addMusic(m);
        musiclist[2].addToListWidget(ui->favorMusicWidget);
    }
}

void MainWidget::local_to_playlist()
{
    int row = ui->localMusicWidget->currentRow();
    if(row >= 0)
    {
        Music m = musiclist[1].getMusic(row);
        musiclist[0].addMusic(m);
        musiclist[0].addToPlayList(playlist);
        musiclist[0].addToListWidget(ui->playListWidget);
    }
}

void MainWidget::favor_to_playlist()
{
    int row = ui->favorMusicWidget->currentRow();
    if(row >= 0)
    {
        Music m = musiclist[2].getMusic(row);
        musiclist[0].addMusic(m);
        musiclist[0].addToPlayList(playlist);
        musiclist[0].addToListWidget(ui->playListWidget);
    }
}

void MainWidget::namelist_delete()
{
    int row = ui->nameListWidget->currentRow();
    if(row >= 0)
    {
        int idx = row + 3;
        musiclist[idx].remove_SQL_all();
        musiclist.erase(musiclist.begin() + idx);
        namelist_refresh();
    }
}

void MainWidget::musiclist_removeMusic()
{
    int row = ui->musicListWidget->currentRow();
    if(row >= 0 && musiclist_index >= 3)
    {
        musiclist[musiclist_index].removeMusic(row);
        musicListWidget_refresh();
    }
}

void MainWidget::musiclist_to_favor()
{
    int row = ui->musicListWidget->currentRow();
    if(row >= 0 && musiclist_index >= 3)
    {
        Music m = musiclist[musiclist_index].getMusic(row);
        musiclist[2].addMusic(m);
        musiclist[2].addToListWidget(ui->favorMusicWidget);
    }
}

void MainWidget::musiclist_to_playlist()
{
    int row = ui->musicListWidget->currentRow();
    if(row >= 0 && musiclist_index >= 3)
    {
        Music m = musiclist[musiclist_index].getMusic(row);
        musiclist[0].addMusic(m);
        musiclist[0].addToPlayList(playlist);
        musiclist[0].addToListWidget(ui->playListWidget);
    }
}
