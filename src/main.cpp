#include "converter.h"
#include "mainwindow.h"

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QTextStream>
#include <QThread>
#include <QTimer>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Ronto");
    QApplication::setOrganizationName("Ronto");
    QApplication::setStyle("Fusion");
    app.setWindowIcon(QIcon(":/icon.png"));
    app.setDesktopFileName("ronto");

    const QStringList args = app.arguments().mid(1);
    // command line mode: ronto --convert <in> <out> <1-10>
    if (args.size() == 4 && args[0] == "--convert") {
        const auto r = Converter::run(args[1], args[2], args[3].toInt());
        QTextStream(stdout) << (r.ok ? QString("ok %1 bytes%2").arg(r.size).arg(r.kept ? " (kept original)" : "") : "error: " + r.error) << "\n";
        return r.ok ? 0 : 1;
    }

    QStringList files;
    for (const QString &a : args)
        if (!a.startsWith('-')) files << QFileInfo(a).absoluteFilePath();

    // Single instance. A lock file decides who is the primary instance (no start-up race when a file
    // manager launches one process per selected file); the others hand their files over and exit.
    const QString user = qEnvironmentVariable("USER", qEnvironmentVariable("USERNAME", "user"));
    const QString key = "ronto-" + user;
    QLockFile lock(QDir::temp().filePath(key + ".lock"));
    if (!lock.tryLock(0)) {
        for (int i = 0; i < 50; ++i) {   // wait up to ~5 s for the primary instance to start listening
            QLocalSocket sock;
            sock.connectToServer(key);
            if (sock.waitForConnected(100)) {
                sock.write((files.join('\n') + '\n').toUtf8());
                sock.waitForBytesWritten(1000);
                return 0;
            }
            QThread::msleep(100);
        }
        // the lock holder does not answer: carry on as an independent window
    }
    QLocalServer::removeServer(key);
    QLocalServer server;
    server.listen(key);

    MainWindow w;
    w.show();
    w.addFiles(files);

    QObject::connect(&server, &QLocalServer::newConnection, &w, [&] {
        QLocalSocket *c = server.nextPendingConnection();
        w.raise();
        w.activateWindow();
        QObject::connect(c, &QLocalSocket::readyRead, &w, [&w, c] {
            QStringList list;
            while (c->canReadLine()) {
                const QString l = QString::fromUtf8(c->readLine()).trimmed();
                if (!l.isEmpty()) list << l;
            }
            w.addFiles(list);
        });
        QObject::connect(c, &QLocalSocket::disconnected, c, &QObject::deleteLater);
    });

    // developer helpers for automated tests
    if (qEnvironmentVariableIsSet("RONTO_W")) w.resize(qEnvironmentVariable("RONTO_W").toInt(), 700);
    if (qEnvironmentVariableIsSet("RONTO_AUTORUN")) {
        QTimer::singleShot(2500, &w, &MainWindow::runAll);
        if (qEnvironmentVariable("RONTO_AUTORUN") == "2") QTimer::singleShot(4500, &w, &MainWindow::runAll);
    }
    if (qEnvironmentVariableIsSet("RONTO_SHOT"))
        QTimer::singleShot(qEnvironmentVariableIsSet("RONTO_AUTORUN") ? 7000 : 3500, &app, [&] {
            w.grab().save(qEnvironmentVariable("RONTO_SHOT"));
            app.quit();
        });
    return app.exec();
}
