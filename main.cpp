#include <QApplication>
#include <QTimer>
#include "mainwindow.h"
#include <signal.h>
#include <atomic>

int main(int argc, char *argv[]) {
    static volatile sig_atomic_t g_stop = 0;
    auto handler = [](int){ g_stop = 1; };
    signal(SIGINT, handler);
    signal(SIGTERM, handler);

    QApplication a(argc, argv);
    MainWindow w;
    w.resize(1280, 800);
    w.show();

    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, [&](){
        if (g_stop) {
            w.shutdown();
            a.quit();
        }
    });
    poll.start(100);

    int ret = a.exec();
    return ret;
}
