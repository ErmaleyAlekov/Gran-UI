#include <QApplication>
#include <QLabel>
#include <QProgressBar>
#include <QTimer>
#include <QVBoxLayout>
#include <array>

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QWidget window;
    window.setWindowTitle("Qt Widgets compact benchmark");
    window.setStyleSheet("QWidget {background:#202830;color:white;font-size:16px} "
        "QProgressBar {background:#354451;border:0} QProgressBar::chunk {background:#59b8ed}");
    QVBoxLayout layout(&window);
    layout.setContentsMargins(24, 24, 24, 24);
    layout.setSpacing(10);
    layout.setAlignment(Qt::AlignTop | Qt::AlignLeft);
    auto* title = new QLabel("Activity monitor");
    title->setStyleSheet("font-size:24px");
    layout.addWidget(title);
    std::array<QProgressBar*, 8> bars{};
    for (unsigned i = 0; i < bars.size(); ++i) {
        layout.addWidget(new QLabel(QString("Channel %1").arg(i + 1)));
        bars[i] = new QProgressBar;
        bars[i]->setFixedSize(880, 12);
        bars[i]->setTextVisible(false);
        bars[i]->setValue(i * 11 + 10);
        layout.addWidget(bars[i]);
    }
    unsigned tick = 0;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, [&] {
        tick = (tick + 1) % 101;
        for (unsigned i = 0; i < bars.size(); ++i)
            bars[i]->setValue((tick + i * 11 + 10) % 101);
    });
    timer.setTimerType(Qt::PreciseTimer);
    timer.start(50);
    window.resize(960, 620);
    window.show();
    return app.exec();
}
