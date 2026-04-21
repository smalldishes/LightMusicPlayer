# Qt 音乐播放器项目 - 保姆级创建教程

## 📚 目录
1. [项目介绍](#项目介绍)
2. [环境准备](#环境准备)
3. [项目结构](#项目结构)
4. [详细创建步骤](#详细创建步骤)
5. [编译运行](#编译运行)
6. [功能说明](#功能说明)
7. [常见问题](#常见问题)

---

## 项目介绍

这是一个使用 Qt5 开发的桌面音乐播放器，具有以下特点：
- 🎵 支持多种音频格式（MP3、WAV、FLAC等）
- 📝 歌词同步显示
- 🎨 自定义皮肤和背景
- 📂 多歌单管理
- 💾 数据库持久化
- 🖥️ 系统托盘支持
- 🎯 右键菜单操作
- 🔄 多种播放模式（列表循环、单曲循环、随机播放）

---

## 环境准备

### 必需软件

1. **Qt Creator**（推荐 5.0 以上版本）
   - 下载地址：https://www.qt.io/download
   - 安装时选择 Qt 5.15.x 或更高版本
   - 确保安装了以下组件：
     - Qt Widgets
     - Qt Multimedia
     - Qt SQL (SQLite)

2. **编译器**
   - Windows: MinGW 64-bit 或 MSVC 2019/2022
   - macOS: Xcode Command Line Tools
   - Linux: GCC/G++

### 验证环境

打开 Qt Creator，检查：
- 工具 → 选项 → Kits → 是否有可用的编译器
- 帮助 → 关于插件 → 确认 Qt Designer 已启用

---

## 项目结构

```
LightMusicPlayer/
├── image/                      # 图片资源目录
│   ├── background/            # 背景图片
│   │   └── default.jpg        # 默认背景
│   ├── image/                 # 主要图标
│   │   ├── play.png          # 播放按钮
│   │   ├── pase.png          # 暂停按钮
│   │   ├── next.png          # 下一首
│   │   └── ...               # 其他图标
│   └── image-hover/           # 悬停状态图标
│       ├── play-hover.png
│       └── ...
├── main.cpp                   # 程序入口
├── MainWidget.h/cpp           # 主窗口类
├── Music.h/cpp                # 歌曲数据模型
├── MusicList.h/cpp            # 歌单管理类
├── MusicListWidget.h/cpp      # 自定义列表控件
├── LyricWidget.h/cpp/ui       # 歌词显示组件
├── MusicListDialog.h/cpp/ui   # 添加歌曲对话框
├── myqss.h                    # QSS样式文件
├── mainWidget.ui              # 主界面UI
├── imagefile.qrc              # 资源文件
└── LightMusicPlayer.pro       # Qt项目文件
```

---

## 详细创建步骤

### 步骤 1：创建新项目

1. 打开 Qt Creator
2. 文件 → 新建文件或项目
3. 选择 "Application" → "Qt Widgets Application"
4. 项目名称：`LightMusicPlayer`
5. 构建系统：选择 `qmake`
6. 类信息：
   - 基类：`QWidget`
   - 类名：`MainWidget`
   - 头文件：`mainWidget.h`
   - 源文件：`MainWidget.cpp`
   - 界面文件：`mainWidget.ui`

### 步骤 2：创建目录结构

在项目根目录下创建以下文件夹：
```bash
mkdir -p image/background
mkdir -p image/image
mkdir -p image/image-hover
```

### 步骤 3：准备图片资源

从参考项目复制所有图片到对应目录，或自行准备图标。

**必需的图标包括：**
- 播放控制：play.png, pase.png, next.png, pre.png
- 播放模式：loop.png, loop-one.png, play-random.png
- 功能按钮：add.png, volumeHandle.png, skin.png, etc.
- 背景图片：default.jpg

### 步骤 4：创建核心类文件

#### 4.1 创建 Music 类（歌曲数据模型）

**Music.h:**
```cpp
#ifndef MUSIC_H
#define MUSIC_H
#include <QString>
#include <QUrl>

class Music
{
private:
    QUrl url;
    QString author;
    QString title;
    qint64 duration; 
    QString albumTitle;
    int audioBitRate;
    void refreshInfo();
    friend class MusicCompare;
public:
    Music(){}
    Music(QUrl iurl);
    QUrl getUrl() const {return url;}
    QString getInfo() const;
    void detail();
    void insertSQL(const QString& name);
    QString getLyricFile();
    friend class MusicList;
};

enum COMPARE{DEFAULT,TITLE,AUTHOR,DURATION,EQUALITY};

class MusicCompare
{
    COMPARE key;
public:
    MusicCompare(){key=DEFAULT;}
    MusicCompare(COMPARE ikey){key=ikey;}
    bool operator()(const Music& A, const Music& B);
};

#endif // MUSIC_H
```

**Music.cpp:** （见前文代码）

#### 4.2 创建 MusicList 类（歌单管理）

**MusicList.h:** （见前文代码）
**MusicList.cpp:** （见前文代码）

#### 4.3 创建 MusicListWidget 类

**MusicListWidget.h:** （见前文代码）
**MusicListWidget.cpp:** （见前文代码）

#### 4.4 创建 LyricWidget 类

**LyricWidget.h:** （见前文代码）
**LyricWidget.cpp:** （见前文代码）

#### 4.5 创建 MusicListDialog 类

**MusicListDialog.h:** （见前文代码）
**MusicListDialog.cpp:** （见前文代码）

#### 4.6 创建 MainWidget 主窗口

**mainWidget.h:** （见前文代码）
**MainWidget.cpp:** （见前文代码）

### 步骤 5：创建 UI 界面

#### 5.1 使用 Qt Designer 设计主界面

1. 双击 `mainWidget.ui` 打开 Qt Designer
2. 设置窗口属性：
   - 大小：1200x800
   - 无边框：在代码中设置 `Qt::FramelessWindowHint`
   - 接受拖放：勾选 `acceptDrops`

3. 添加主要控件：
   - **左侧导航区：**
     - QPushButton: btnCurMusic (当前播放)
     - QPushButton: btnLocalMusic (本地音乐)
     - QPushButton: btnFavorMusic (我喜欢)
     - QListWidget: nameListWidget (我的歌单列表)
     - QPushButton: btnAddMusicList (添加歌单)

   - **中间内容区：**
     - QStackedWidget: stackedWidget (多页面切换)
       - page_0: playListWidget (当前播放列表)
       - page_1: localMusicWidget (本地音乐列表)
       - page_2: favorMusicWidget (我喜欢列表)
       - page_3: musicListWidget (自定义歌单)
       - page_4: lyricWidget (歌词显示)

   - **底部控制区：**
     - QPushButton: btnPre (上一首)
     - QPushButton: btnPlay (播放/暂停)
     - QPushButton: btnNext (下一首)
     - QPushButton: btnPlayMode (播放模式)
     - QSlider: positionSlider (进度条)
     - QLabel: positionLabel (时间显示)
     - QLabel: infoLabel (歌曲信息)
     - QLabel: coverLabel (封面)

   - **右侧控制区：**
     - QSlider: volumeSlider (音量)
     - QPushButton: btnVolume (音量按钮)
     - QPushButton: btnAdd (添加音乐)

   - **顶部标题栏：**
     - QPushButton: btnMin (最小化)
     - QPushButton: btnQuit (关闭)
     - QPushButton: btnSkin (换肤)
     - QPushButton: btnAbout (关于)

4. 设置样式：
   - 为每个按钮设置 StyleSheet
   - 使用背景图片和悬停效果

#### 5.2 创建 LyricWidget.ui

1. 新建 Qt Designer Form Class
2. 基类选择：QWidget
3. 添加 7 个 QLabel 用于显示歌词行
4. 设置字体和颜色样式

#### 5.3 创建 MusicListDialog.ui

1. 新建 Qt Designer Form Class
2. 基类选择：QDialog
3. 添加：
   - MusicListWidget: listWidget
   - QDialogButtonBox: buttonBox
   - QLabel: 提示信息

### 步骤 6：创建资源文件

**imagefile.qrc:**
```xml
<RCC>
    <qresource prefix="/image">
        <file>image/background/default.jpg</file>
        <file>image/image/play.png</file>
        <!-- 添加所有图片资源 -->
    </qresource>
</RCC>
```

在 Qt Creator 中：
1. 右键项目 → 添加新文件 → Qt → Qt Resource File
2. 命名为 `imagefile.qrc`
3. 右键 .qrc 文件 → 添加现有文件
4. 选择所有图片文件

### 步骤 7：配置项目文件

**LightMusicPlayer.pro:**
```pro
QT       += core gui sql
QT       += multimedia

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = LightMusicPlayer
TEMPLATE = app

CONFIG += c++11

SOURCES += \
    main.cpp \
    Music.cpp \
    MainWidget.cpp \
    MusicListWidget.cpp \
    MusicList.cpp \
    MusicListDialog.cpp \
    LyricWidget.cpp

HEADERS += \
    Music.h \
    myQSS.h \
    MainWidget.h \
    MusicListWidget.h \
    MusicList.h \
    MusicListDialog.h \
    LyricWidget.h

FORMS += \
    MusicListDialog.ui \
    mainWidget.ui \
    LyricWidget.ui

RESOURCES += \
    imagefile.qrc

RC_ICONS = LightMusicPlayer.ico
```

### 步骤 8：创建样式文件

**myqss.h:** （见前文代码）

这个文件包含所有按钮的 QSS 样式定义，使用内联函数返回样式字符串。

---

## 编译运行

### 方法一：使用 Qt Creator

1. 打开 `LightMusicPlayer.pro`
2. 选择构建套件（Kit）：Desktop Qt 5.15.x MinGW 64-bit
3. 点击左下角的 🔨 构建按钮
4. 点击 ▶ 运行按钮

### 方法二：命令行编译

```bash
# 进入项目目录
cd LightMusicPlayer

# 生成 Makefile
qmake LightMusicPlayer.pro

# 编译
make

# 运行
./release/LightMusicPlayer.exe  # Windows
./LightMusicPlayer              # Linux/macOS
```

### 首次运行

1. 程序会在当前目录创建 `music.db` 数据库文件
2. 默认显示主界面
3. 点击 "添加本地音乐" 按钮添加歌曲
4. 双击歌曲即可播放

---

## 功能说明

### 1. 音乐播放控制

- **播放/暂停**：点击播放按钮或按空格键
- **上一首/下一首**：Alt+Left / Alt+Right
- **进度拖动**：拖动进度条跳转到指定位置
- **音量控制**：拖动右侧音量滑块

### 2. 播放模式

点击播放模式按钮循环切换：
- 🔄 列表循环
- 🔂 单曲循环
- 🔀 随机播放

### 3. 歌单管理

**默认歌单：**
- 当前播放：临时播放列表，不保存到数据库
- 本地音乐：自动扫描的音乐，保存到数据库
- 我喜欢：收藏的音乐

**自定义歌单：**
- 点击 "+" 按钮创建新歌单
- 右键歌单名可删除
- 双击歌单名查看内容

### 4. 添加音乐

**方式一：** 点击 "添加本地音乐" 按钮
**方式二：** 拖拽音乐文件到窗口
**方式三：** 右键歌单 → 添加音乐

### 5. 歌词显示

1. 确保有同名的 .lrc 歌词文件
2. 歌词文件应与音乐文件在同一目录
3. 点击歌词按钮进入歌词界面
4. 歌词会随播放进度自动滚动

### 6. 右键菜单

在不同列表右键点击可获得不同操作：
- 移除歌曲
- 添加到我喜欢
- 添加到当前播放
- 在文件夹中打开
- 查看歌曲详情

### 7. 排序和整理

每个歌单都提供排序按钮：
- 按歌手名排序
- 按歌曲名排序
- 按时长排序
- 整理（去重并排序）

### 8. 系统托盘

- 关闭窗口后最小化到托盘
- 双击托盘图标恢复窗口
- 右键托盘图标可控制播放

### 9. 换肤功能

- 点击皮肤按钮
- 选择默认背景或自定义图片
- 支持 JPG、PNG、BMP 格式

---

## 常见问题

### Q1: 编译错误 "QMediaPlayer: No such file or directory"

**解决方案：**
在 .pro 文件中添加：
```pro
QT += multimedia
```
然后重新运行 qmake。

### Q2: 无法播放音乐

**可能原因：**
1. 缺少编解码器
   - Windows: 安装 K-Lite Codec Pack
   - Linux: 安装 gstreamer 插件
2. 文件格式不支持
   - 尝试 MP3 格式

### Q3: 歌词不显示

**检查项：**
1. 歌词文件是否存在且同名
2. 歌词文件格式是否正确（LRC 格式）
3. 编码是否为 UTF-8

### Q4: 数据库错误

**解决方案：**
1. 检查 SQLite 驱动是否安装
2. 删除 `music.db` 重新运行
3. 确保有写入权限

### Q5: 界面显示异常

**可能原因：**
1. 图片资源路径错误
   - 检查 .qrc 文件
   - 重新构建资源
2. QSS 样式语法错误
   - 检查样式字符串

### Q6: 中文乱码

**解决方案：**
1. 确保源文件保存为 UTF-8 编码
2. 在 .pro 文件中添加：
```pro
QMAKE_CXXFLAGS += -execution-charset:utf-8
```

### Q7: 窗口无法拖动

**检查：**
确保实现了鼠标事件：
```cpp
void mousePressEvent(QMouseEvent *event) override;
void mouseMoveEvent(QMouseEvent *event) override;
```

### Q8: 系统托盘不显示

**Windows:**
- 检查任务栏设置
- 可能在隐藏图标区域

**Linux:**
- 需要安装系统托盘支持
- KDE/GNOME 可能需要额外配置

---

## 进阶开发建议

### 1. 功能扩展

- 🎤 在线歌词搜索
- 📻 网络电台
- ☁️ 云同步
- 🎹 均衡器
- ⏰ 定时关闭
- 📊 播放统计

### 2. 性能优化

- 使用线程加载音乐元数据
- 异步读取歌词文件
- 缓存常用数据
- 优化数据库查询

### 3. 界面美化

- 添加动画效果
- 实现毛玻璃效果
- 支持主题切换
- 自适应布局

### 4. 代码优化

- 使用智能指针
- 实现观察者模式
- 添加单元测试
- 完善错误处理

---

## 学习资源

### Qt 官方文档
- https://doc.qt.io/qt-5/
- Qt Widgets 模块
- Qt Multimedia 模块
- Qt SQL 模块

### 推荐教程
- Qt 官方示例
- B站 Qt 入门教程
- 《C++ GUI Qt 编程》

### 社区
- Qt Forum: https://forum.qt.io/
- Stack Overflow: qt 标签
- GitHub: 开源 Qt 项目

---

## 许可证

本项目仅供学习参考，请遵守 Qt 开源协议。

---

## 联系方式

如有问题，欢迎交流讨论！

**祝你开发愉快！** 🎉
