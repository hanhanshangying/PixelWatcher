#include "PixelWatcher.h"
#include <QtWidgets/QApplication>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("PixelWatcher");
    a.setApplicationVersion("3.0.0");

    QFont globalFont;
    globalFont.setFamily("Microsoft YaHei");
    a.setFont(globalFont);

    PixelWatcher w;

    // 解析命令行参数：支持直接传入图片文件路径
    // 例如：PixelWatcher.exe "C:\photos\test.png"
    // Windows 文件关联和右键菜单会通过此方式传递文件
    QCommandLineParser parser;
    parser.addPositionalArgument("file", QCoreApplication::translate("main", "Image file to open"));
    parser.process(a);

    QStringList args = parser.positionalArguments();
    if (!args.isEmpty()) {
        w.openFile(args.first());
    }

    w.show();
    return a.exec();
}
