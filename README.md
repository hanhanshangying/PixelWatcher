# PixelWatcher V3.0.0

PixelWatcher 是一款基于 **Qt 5.15** 的轻量级图像查看与分析工具，参照 Visual Studio 插件 Image Watch 的设计理念，在 [PixViewer V2.2.0](https://github.com/xiaoguo1417/PixViewer) 基础上全面重构。

针对图像处理领域的像素级查看需求，提供高倍缩放下的灰度值显示、ROI 区域截取、双图对比、图像统计信息等功能，适用于算法调试、图像质量评估等场景。

## 功能概览

### 1 图像查看

| 功能 | 说明 |
| --- | --- |
| 多格式支持 | PNG、BMP、JPG、JPEG、TIFF、GIF、WebP、ICO、TGA 等 |
| 像素值实时查看 | 鼠标悬浮时状态栏显示坐标及像素值（灰度或 R/G/B 三通道） |
| 超高倍缩放像素值标注 | 放大超过 64 倍时，每个像素点直接在图像上标注灰度值，文字居中显示于背景块中 |
| 像素网格 | 高倍缩放时显示像素边界网格线，清晰区分每个像素 |
| 滚轮缩放 | 鼠标滚轮缩放，以鼠标位置为焦点，每次缩放比例 1/0.707 |
| 拖拽平移 | 鼠标左键拖动图像 |
| 自适应窗口 | 双击或点击工具栏居中按钮，自动适配窗口大小 |
| 文件夹内浏览 | 打开图片后自动扫描同文件夹内所有图像，支持左右箭头键 / 底部导航按钮切换 |
| 资源管理器排序 | 文件列表按 Windows 资源管理器自然顺序排列（StrCmpLogicalW） |

### 2 图像统计信息

单图模式下右下角实时显示当前图像的统计信息：

- **灰度图像**：显示灰度通道的最小值、最大值、均值、标准差
- **RGB 图像**：分别显示 R、G、B 三个通道的最小值、最大值、均值、标准差
- 统计信息随窗口大小智能缩放
- 大图采用异步计算，先显示图像再更新统计结果

### 3 ROI 截图

参照主流截图工具逻辑，升级了 ROI 区域截取功能：

| 功能 | 说明 |
| --- | --- |
| 区域选取 | 进入截图模式后，左键拖动形成截取区域，区域外灰色蒙版，选区虚线框标识 |
| 精确调整 | 拖动选区边缘调整大小和位置；左下角预览窗口可精确输入坐标和尺寸 |
| 截图内缩放 | 截图模式下右键拖动平移，滚轮缩放 |
| 区域保存 | 保存截取区域到指定路径（支持 PNG、BMP、JPG、TIFF） |

### 4 图像对比

支持同步 / 异步两种模式对比两幅图像：

| 功能 | 说明 |
| --- | --- |
| 双图加载 | 左右分栏分别加载参考图和对比图（需尺寸和通道数一致） |
| 同步模式 | 两幅图像联动缩放和平移，方便逐像素对比 |
| 异步模式 | 两幅图像独立操作，各自缩放和平移 |

### 5 窗口系统集成

| 功能 | 说明 |
| --- | --- |
| 文件关联 | 安装时可关联 .png、.bmp、.jpg、.tif 等格式，双击即用 PixelWatcher 打开 |
| 右键菜单 | 安装时可选添加"使用 PixelWatcher 打开"到图像文件右键菜单 |
| 命令行打开 | 支持 `PixelWatcher.exe "path\to\image.png"` 直接打开指定文件 |
| 窗口标题 | 显示应用名与当前文件名 |

## 项目结构

```
PixelWatcher/
├── PixelWatcher/
│   ├── main.cpp                  # 程序入口，命令行参数解析
│   ├── PixelWatcher.h/cpp           # 主窗口，模式切换与模块协调
│   ├── PixelWatcher.ui              # 主界面 UI 布局
│   ├── PixelWatcher.qrc             # Qt 资源文件
│   ├── PixelWatcher.rc              # Windows 资源文件（图标、版本信息）
│   ├── ImageDocument.h/cpp       # 图像数据文档（加载、统计、像素访问）
│   ├── ImageViewWidget.h/cpp     # 图像渲染控件（绘制、缩放、交互）
│   ├── CoordinateTransform.h/cpp # 坐标变换（世界坐标 ↔ 屏幕坐标）
│   ├── RoiSelector.h/cpp         # ROI 截图选区管理
│   ├── ComparePanel.h/cpp        # 图像对比面板
│   ├── ImageShot.h/cpp/ui        # 截图操作面板
│   ├── About.h/cpp/ui            # 关于对话框
│   ├── setup.iss                 # Inno Setup 安装脚本
│   ├── ChineseSimplified.isl     # 中文安装界面语言包
│   ├── resources/                # 图标资源
│   │   ├── app_icon.ico          # 应用图标
│   │   ├── prev.svg / next.svg   # 导航箭头
│   │   └── ...                   # 其他工具栏图标
│   └── lena.bmp                  # 默认测试图片
├── PixelWatcher.sln                 # Visual Studio 解决方案
├── .gitignore
├── LICENSE
└── README.md
```

## 编译构建

### 环境要求

- **Qt** 5.15.2 (MSVC 2019 64-bit)
- **Visual Studio** 2019+ (需包含 C++ 桌面开发工作负载)
- **Qt VS Tools** (Visual Studio Qt 插件)

### 编译步骤

1. 克隆仓库：
   ```bash
   git clone https://github.com/hanhanshangying/PixelWatcher.git
   ```

2. 用 Visual Studio 打开 `PixelWatcher.sln`

3. 在 Qt VS Tools 中配置 Qt 版本路径（指向 `Qt\5.15.2\msvc2019_64`）

4. 选择 **Release x64** 配置，生成解决方案

### 生成安装包

需安装 [Inno Setup 6](https://jrsoftware.org/isinfo.php)，编译完成后：

1. 将 `PixelWatcher.exe` 及 Qt 依赖 DLL 复制到 `PixelWatcher/deploy/` 目录
2. 执行：
   ```bash
   ISCC setup.iss
   ```
3. 安装包输出到 `setup_output/PixelWatcher_Setup_3.0.0.exe`

## 技术要点

| 项目 | 实现方式 |
| --- | --- |
| 坐标变换 | `CoordinateTransform` 封装 QTransform，支持世界坐标与屏幕坐标互转 |
| 高倍缩放渲染 | 超过阈值时叠加像素网格和灰度值文字层 |
| 像素值绘制优化 | 0-255 字符串查表、scanLine 直接内存访问、批量绘制减少画笔切换 |
| 统计信息优化 | 单次遍历计算均值和方差 `Var = E[X²] - (E[X])²`；异步延迟计算避免阻塞渲染 |
| 文件夹扫描 | StrCmpLogicalW 实现 Windows 资源管理器自然排序 |
| 浮层自适应 | 导航按钮和统计标签基于窗口短边动态缩放 |

## 致谢

- 原始项目 [PixViewer V2.2.0](https://github.com/xiaoguo1417/PixViewer)

## 开源协议

本项目基于 [MIT License](LICENSE) 开源。
