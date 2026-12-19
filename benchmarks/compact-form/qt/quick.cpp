#include <QGuiApplication>
#include <QQuickView>
#include <QUrl>

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    QQuickView view;
    view.setTitle("Qt Quick compact benchmark");
    view.setSource(QUrl::fromLocalFile(QCoreApplication::applicationDirPath() + "/form.qml"));
    if (view.status() == QQuickView::Error) return 1;
    view.show();
    return app.exec();
}
