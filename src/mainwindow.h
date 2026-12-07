#pragma once
#include <QFontMetrics>
#include <QHash>
#include <QLabel>
#include <QList>
#include <QPainter>
#include <QPixmap>
#include <QSet>
#include <QSettings>
#include <QThreadPool>
#include <QTimer>
#include <QWidget>
#include <atomic>

class QCheckBox;
class QComboBox;
class QFrame;
class QListWidget;
class QPushButton;
class QSlider;

// Label that shortens its text with "…" instead of forcing the layout wider
class ElidedLabel : public QLabel {
public:
    using QLabel::QLabel;
    QSize minimumSizeHint() const override { return QSize(8, QLabel::sizeHint().height()); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setPen(palette().windowText().color());
        p.setFont(font());
        p.drawText(rect(), int(alignment()) | Qt::AlignVCenter, fontMetrics().elidedText(text(), Qt::ElideMiddle, width()));
    }
};

struct Est { qint64 size = -1; bool kept = false; };

struct Item {
    QString src;
    QString savedAs;           // file name of the last save
    qint64 savedSize = -1;
    QString note;
    int status = 0;            // 0 new, 1 working, 2 done, 3 skipped, 4 error
    QPixmap thumb;
    qint64 orig = 0;
    QHash<int, Est> est;       // estimated output size per level
};

class MainWindow : public QWidget {
    Q_OBJECT
public:
    MainWindow();
    void addFiles(const QStringList &paths);

public slots:
    void runAll();

protected:
    void dragEnterEvent(QDragEnterEvent *e) override;
    void dragLeaveEvent(QDragLeaveEvent *e) override;
    void dropEvent(QDropEvent *e) override;
    void changeEvent(QEvent *e) override;

private:
    QString T(const char *key, const QString &a = QString(), const QString &b = QString()) const;
    QString sz(qint64 b) const;
    void retranslate();
    void applyTheme();
    void rebuildList();
    void browse();
    void setOver(bool on);
    void startEstimates();
    void refreshSummary();
    void chooseOutDir();
    void resetStatuses();
    void fitMinimum();
    bool wantDark() const;

    QSettings s;
    QString langSetting = "system", themeSetting = "system";   // what the user chose
    QString lang = "en";                                        // effective language code
    int level = 7;
    bool dark = false, working = false, showRunMsg = false;
    QString outDir;
    QList<Item> items;
    std::atomic<int> curLevel{7};
    QThreadPool estPool;
    QTimer estTimer;
    QSet<QString> inflight;

    QLabel *brand;
    ElidedLabel *lvName, *allPath;
    QLabel *hint, *status;
    QSlider *slider;
    QComboBox *themeBox, *langBox;
    QFrame *drop;
    QListWidget *list;
    QCheckBox *allBox;
    QPushButton *browseBtn, *clearBtn, *allBtn, *okBtn;
};
