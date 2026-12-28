#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlEngine>
#include <QQuickView>
#include <QTimer>

#include <cstdlib>
#include <map>
#include <memory>
#include <utility>

// The lessons contain just one or two small views. Comparing their contents
// works with atomic saves and on systems without filesystem notifications.
static auto read_views(const QDir &folder)
{
    std::map<QString, QByteArray> views;
    for (const auto &name : folder.entryList({"*.qml"}, QDir::Files)) {
        QFile file{folder.filePath(name)};
        if (!name.startsWith("tst_") && file.open(QIODevice::ReadOnly))
            views.emplace(name, file.readAll());
    }
    return views;
}

int main(int argc, char *argv[])
{
    qputenv("QML_DISABLE_DISK_CACHE", "1");
    QGuiApplication app{argc, argv};
    const auto args = app.arguments();
    if (args.size() != 3 && args.size() != 4) {
        qCritical("Usage: preview Main.qml import-directory [snapshot.png]");
        return EXIT_FAILURE;
    }

    const QFileInfo source{args.at(1)};
    const QDir folder = source.absoluteDir();
    const auto title = qEnvironmentVariable("WORKSHOP_TITLE", "Preview") + "  /  " + folder.dirName();
    std::unique_ptr<QQuickView> view;

    // Reload with a fresh engine so edits to child components take effect too.
    // Keep the last working window if an intermediate save has a syntax error.
    const auto reload = [&] {
        auto next = std::make_unique<QQuickView>();
        next->engine()->addImportPath(args.at(2));
        next->setResizeMode(QQuickView::SizeRootObjectToView);
        next->setSource(QUrl::fromLocalFile(source.absoluteFilePath()));
        if (next->status() != QQuickView::Ready) {
            if (view)
                view->setTitle(title + "  /  Fix errors in the terminal");
            return;
        }
        next->setTitle(title);
        next->setMinimumSize({360, 320});
        if (view)
            next->setGeometry(view->geometry());
        next->show();
        view = std::move(next);
    };
    reload();
    if (!view)
        return EXIT_FAILURE;

    if (args.size() == 4) {
        QTimer::singleShot(300, &app, [&] {
            app.exit(view->grabWindow().save(args.last()) ? EXIT_SUCCESS : EXIT_FAILURE);
        });
        return app.exec();
    }

    auto last = read_views(folder);
    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, &app, [&] {
        auto current = read_views(folder);
        if (current != last) {
            last = std::move(current);
            reload();
        }
    });
    poll.start(350);
    return app.exec();
}
