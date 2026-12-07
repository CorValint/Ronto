#include "mainwindow.h"
#include "converter.h"
#include "i18n.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QEventLoop>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QImageReader>
#include <QListWidget>
#include <QLocale>
#include <QMimeData>
#include <QPushButton>
#include <QScrollBar>
#include <QSlider>
#include <QStyle>
#include <QStyleHints>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QtConcurrent>

static const char *EMO[10] = {"🥔", "📱", "📠", "👵", "🆗", "🧐", "😎", "☕", "🔍", "✨"};

static bool systemIsDark() {
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    const Qt::ColorScheme cs = QGuiApplication::styleHints()->colorScheme();
    if (cs != Qt::ColorScheme::Unknown) return cs == Qt::ColorScheme::Dark;
#endif
    return QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
}

MainWindow::MainWindow() : s("Ronto", "Ronto") {
    setObjectName("root");
    setAttribute(Qt::WA_StyledBackground, true);
    setAcceptDrops(true);
    setWindowTitle("Ronto");
    resize(780, 700);
    estPool.setMaxThreadCount(2);
    estTimer.setSingleShot(true);
    estTimer.setInterval(250);

    const I18n &i18n = I18n::instance();
    level = qBound(1, s.value("level", 7).toInt(), 10);
    curLevel = level;
    langSetting = s.value("lang", "system").toString();
    if (langSetting != "system" && !i18n.has(langSetting)) langSetting = "system";
    themeSetting = s.value("theme", "system").toString();
    if (themeSetting != "light" && themeSetting != "dark") themeSetting = "system";
    s.remove("outDir");   // the shared output folder is not remembered between launches
    lang = i18n.resolve(langSetting);
    dark = wantDark();

    // header
    auto *logo = new QLabel;
    logo->setPixmap(QPixmap(":/icon.png").scaled(46, 46, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    brand = new QLabel("Ronto");
    brand->setObjectName("brand");
    auto *left = new QWidget;
    auto *lh = new QHBoxLayout(left);
    lh->setContentsMargins(0, 0, 0, 0);
    lh->addWidget(logo);
    lh->addWidget(brand);
    lh->addStretch();

    slider = new QSlider(Qt::Horizontal);
    slider->setRange(1, 10);
    slider->setPageStep(1);
    slider->setMinimumHeight(34);
    slider->setValue(level);
    lvName = new ElidedLabel;
    lvName->setAlignment(Qt::AlignCenter);
    lvName->setObjectName("lvName");
    auto *mid = new QWidget;
    mid->setMinimumWidth(90);   // on narrow windows the slider shrinks instead of overlapping the rest
    mid->setMaximumWidth(440);
    auto *mv = new QVBoxLayout(mid);
    mv->setContentsMargins(0, 0, 0, 0);
    mv->addWidget(slider);
    mv->addWidget(lvName);

    themeBox = new QComboBox;
    themeBox->addItems({"", "", ""});   // system / light / dark (texts set in retranslate)
    langBox = new QComboBox;
    langBox->addItem("");               // system default
    for (const QString &c : i18n.codes()) langBox->addItem(i18n.nativeName(c), c);
    // long entries must not widen the window: show at most ~10 characters, the popup lists show everything
    for (QComboBox *b : {themeBox, langBox}) {
        b->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        b->setMinimumContentsLength(10);
    }
    auto *right = new QWidget;
    auto *rh = new QHBoxLayout(right);
    rh->setContentsMargins(0, 0, 0, 0);
    rh->addStretch();
    rh->addWidget(themeBox);
    rh->addWidget(langBox);

    auto *top = new QHBoxLayout;
    top->addWidget(left, 1);
    top->addWidget(mid, 2);
    top->addWidget(right, 1);

    // drop area
    drop = new QFrame;
    drop->setObjectName("drop");
    hint = new QLabel;
    hint->setObjectName("hint");
    hint->setAlignment(Qt::AlignCenter);
    list = new QListWidget;
    list->setSelectionMode(QAbstractItemView::NoSelection);
    list->setFocusPolicy(Qt::NoFocus);
    list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    browseBtn = new QPushButton;
    browseBtn->setObjectName("primary");
    browseBtn->setCursor(Qt::PointingHandCursor);
    clearBtn = new QPushButton;
    clearBtn->setCursor(Qt::PointingHandCursor);
    auto *db = new QHBoxLayout;
    db->addStretch();
    db->addWidget(browseBtn);
    db->addWidget(clearBtn);
    db->addStretch();
    auto *dv = new QVBoxLayout(drop);
    dv->setContentsMargins(14, 14, 14, 14);
    dv->addStretch();
    dv->addWidget(hint);
    dv->addWidget(list, 1);
    dv->addStretch();
    dv->addLayout(db);

    // shared output folder
    allBox = new QCheckBox;
    allPath = new ElidedLabel;
    allPath->setObjectName("allPath");
    allBtn = new QPushButton;
    allBtn->setCursor(Qt::PointingHandCursor);
    auto *ah = new QHBoxLayout;
    ah->addWidget(allBox);
    ah->addWidget(allPath, 1);
    ah->addWidget(allBtn);

    // bottom row
    status = new QLabel;
    status->setWordWrap(true);
    status->setMinimumWidth(10);
    okBtn = new QPushButton("OK");
    okBtn->setObjectName("primary");
    okBtn->setCursor(Qt::PointingHandCursor);
    okBtn->setMinimumWidth(150);
    auto *bot = new QHBoxLayout;
    bot->addWidget(status, 1);
    bot->addWidget(okBtn);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);
    root->addLayout(top);
    root->addWidget(drop, 1);
    root->addLayout(ah);
    root->addLayout(bot);

    connect(slider, &QSlider::valueChanged, this, [this](int v) {
        level = v; curLevel = v; s.setValue("level", v);
        resetStatuses();
        retranslate(); rebuildList(); estTimer.start();
    });
    connect(&estTimer, &QTimer::timeout, this, &MainWindow::startEstimates);
    connect(themeBox, &QComboBox::activated, this, [this](int i) {
        themeSetting = i == 1 ? "light" : i == 2 ? "dark" : "system";
        s.setValue("theme", themeSetting);
        dark = wantDark();
        applyTheme();
    });
    connect(langBox, &QComboBox::activated, this, [this](int i) {
        langSetting = i == 0 ? QString("system") : langBox->itemData(i).toString();
        s.setValue("lang", langSetting);
        lang = I18n::instance().resolve(langSetting);
        retranslate();
        rebuildList();
    });
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
        if (themeSetting == "system" && wantDark() != dark) { dark = wantDark(); applyTheme(); }
    });
#endif
    connect(browseBtn, &QPushButton::clicked, this, &MainWindow::browse);
    connect(clearBtn, &QPushButton::clicked, this, [this] {
        if (working) return;
        items.clear(); showRunMsg = false; status->clear();
        retranslate(); rebuildList();
    });
    connect(allBtn, &QPushButton::clicked, this, &MainWindow::chooseOutDir);
    connect(allBox, &QCheckBox::toggled, this, [this](bool on) {
        if (on && outDir.isEmpty()) { chooseOutDir(); if (outDir.isEmpty()) allBox->setChecked(false); }
        retranslate();
    });
    connect(okBtn, &QPushButton::clicked, this, &MainWindow::runAll);

    themeBox->setCurrentIndex(themeSetting == "light" ? 1 : themeSetting == "dark" ? 2 : 0);
    langBox->setCurrentIndex(langSetting == "system" ? 0 : qMax(0, langBox->findData(langSetting)));
    applyTheme();
    retranslate();
    rebuildList();
}

bool MainWindow::wantDark() const {
    return themeSetting == "dark" || (themeSetting == "system" && systemIsDark());
}

// Follow the system theme when the OS palette changes (Qt < 6.5 has no colour-scheme signal)
void MainWindow::changeEvent(QEvent *e) {
    if (e->type() == QEvent::ApplicationPaletteChange && themeSetting == "system") {
        QTimer::singleShot(0, this, [this] { if (wantDark() != dark) { dark = wantDark(); applyTheme(); } });
    }
    QWidget::changeEvent(e);
}

QString MainWindow::T(const char *key, const QString &a, const QString &b) const {
    QString t = I18n::instance().text(lang, key);
    t.replace("{0}", a).replace("{1}", b);
    return t;
}

QString MainWindow::sz(qint64 b) const {
    return QLocale(lang).formattedDataSize(b, 1, QLocale::DataSizeTraditionalFormat);
}

void MainWindow::fitMinimum() {
    layout()->activate();
    // never let the window shrink below what the layout needs (or a readable minimum)
    setMinimumSize(layout()->totalMinimumSize().expandedTo(QSize(560, 580)));
}

void MainWindow::retranslate() {
    lvName->setText(QString("%1/10  %2 %3").arg(level).arg(QString::fromUtf8(EMO[level - 1]),
                                                           I18n::instance().level(lang, level - 1)));
    themeBox->setItemText(0, T("system"));
    themeBox->setItemText(1, T("theme_light"));
    themeBox->setItemText(2, T("theme_dark"));
    langBox->setItemText(0, T("system"));
    hint->setText(T("drop"));
    browseBtn->setText(items.isEmpty() ? T("browse") : T("more"));
    clearBtn->setText(T("clear"));
    clearBtn->setVisible(!items.isEmpty());
    allBox->setText(T("all_same"));
    allPath->setText(outDir.isEmpty() ? "—" : QDir::toNativeSeparators(outDir));
    allBtn->setText(T("pick"));
    allBtn->setEnabled(allBox->isChecked());
    allPath->setEnabled(allBox->isChecked());
    refreshSummary();
    fitMinimum();
}

void MainWindow::applyTheme() {
    const QString bg = dark ? "#14111f" : "#f6f3ff", fg = dark ? "#ece8f7" : "#221b3a",
                  card = dark ? "#1e1a2e" : "#ffffff", line = dark ? "#3b3357" : "#d9d2ee",
                  acc = dark ? "#9b7bff" : "#7c3aed", acc2 = dark ? "#ff9a4d" : "#f97316",
                  dim = dark ? "#9d97b3" : "#7a7390";
    QString q = R"(
QWidget#root{background:%BG%;}
QWidget{color:%FG%;font-size:15px;}
QLabel{background:transparent;}
QLabel#brand{font-size:24px;font-weight:800;}
QLabel#lvName{font-size:17px;font-weight:600;}
QLabel#hint{font-size:20px;font-weight:600;}
QLabel#destLbl{color:%DIM%;font-size:13px;}
QLabel#nameLbl{font-weight:700;}
QLabel#allPath:disabled{color:%DIM%;}
QCheckBox{spacing:8px;}
QCheckBox::indicator{width:18px;height:18px;border-radius:6px;border:2px solid %LINE%;background:%CARD%;}
QCheckBox::indicator:checked{background:%ACC%;border-color:%ACC%;}
QFrame#drop{background:%CARD%;border:3px dashed %LINE%;border-radius:24px;}
QFrame#drop[over="true"]{border-color:%ACC%;}
QListWidget{background:transparent;border:none;outline:0;}
QListWidget::item{background:%BG%;border:1px solid %LINE%;border-radius:14px;margin:3px 12px 3px 0;}
QPushButton,QComboBox{background:%CARD%;border:1px solid %LINE%;border-radius:12px;padding:8px 14px;}
QPushButton:disabled{color:%DIM%;}
QComboBox::drop-down{border:none;width:22px;}
QComboBox QAbstractItemView{background:%CARD%;color:%FG%;selection-background-color:%ACC%;border:1px solid %LINE%;}
QPushButton#primary{color:white;font-weight:700;border:none;padding:12px 30px;border-radius:14px;
  background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 %ACC%,stop:1 %ACC2%);}
QPushButton#primary:disabled{background:%LINE%;color:%FG%;}
QToolButton{background:%CARD%;border:1px solid %LINE%;border-radius:11px;padding:2px 8px;}
QSlider::groove:horizontal{height:10px;border-radius:5px;background:%LINE%;}
QSlider::sub-page:horizontal{border-radius:5px;background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 %ACC2%,stop:1 %ACC%);}
QSlider::handle:horizontal{background:white;border:5px solid %ACC%;width:18px;height:18px;margin:-10px 0;border-radius:14px;}
QScrollBar:vertical{background:transparent;width:10px;margin:4px 0 4px 0;}
QScrollBar::handle:vertical{background:%LINE%;border-radius:5px;min-height:30px;}
QScrollBar::add-line,QScrollBar::sub-line{height:0;}
)";
    q.replace("%BG%", bg).replace("%FG%", fg).replace("%CARD%", card).replace("%LINE%", line)
     .replace("%ACC2%", acc2).replace("%ACC%", acc).replace("%DIM%", dim);
    qApp->setStyleSheet(q);
}

void MainWindow::setOver(bool on) {
    drop->setProperty("over", on);
    drop->style()->unpolish(drop);
    drop->style()->polish(drop);
}

void MainWindow::dragEnterEvent(QDragEnterEvent *e) {
    if (!working && e->mimeData()->hasUrls()) { e->acceptProposedAction(); setOver(true); }
}
void MainWindow::dragLeaveEvent(QDragLeaveEvent *) { setOver(false); }
void MainWindow::dropEvent(QDropEvent *e) {
    setOver(false);
    QStringList p;
    for (const QUrl &u : e->mimeData()->urls())
        if (u.isLocalFile()) p << u.toLocalFile();
    addFiles(p);
}

void MainWindow::resetStatuses() {
    if (working) return;
    showRunMsg = false;
    for (Item &i : items) { i.status = 0; i.note.clear(); i.savedAs.clear(); i.savedSize = -1; }
}

void MainWindow::addFiles(const QStringList &paths) {
    if (working) return;
    for (const QString &p : paths) {
        const QString abs = QFileInfo(p).absoluteFilePath();
        if (!Converter::isImageName(abs) || !QFileInfo::exists(abs)) continue;
        bool dup = false;
        for (const Item &i : items) dup = dup || i.src == abs;
        if (dup) continue;
        Item it;
        it.src = abs;
        it.orig = QFileInfo(abs).size();
        QImageReader r(abs);
        r.setAutoTransform(true);
        QSize sc = r.size();
        if (sc.isValid()) { sc.scale(104, 104, Qt::KeepAspectRatioByExpanding); r.setScaledSize(sc); }
        const QImage img = r.read();
        if (!img.isNull()) {
            const QImage sq = img.copy((img.width() - 104) / 2, (img.height() - 104) / 2, 104, 104);
            it.thumb = QPixmap::fromImage(sq.isNull() ? img : sq);
        }
        items << it;
    }
    showRunMsg = false;
    retranslate();
    rebuildList();
    estTimer.start();
}

// Computes, in the background, the size each image will have at the current level (really encodes it).
void MainWindow::startEstimates() {
    for (const Item &it : items) {
        if (it.est.contains(level)) continue;
        const QString key = it.src + "|" + QString::number(level);
        if (inflight.contains(key)) continue;
        inflight.insert(key);
        auto *w = new QFutureWatcher<Converter::Result>(this);
        connect(w, &QFutureWatcher<Converter::Result>::finished, this, [this, w, src = it.src, lv = level] {
            const Converter::Result r = w->result();
            w->deleteLater();
            inflight.remove(src + "|" + QString::number(lv));
            if (r.error == "skipped") return;
            for (Item &i : items)
                if (i.src == src) i.est[lv] = Est{r.ok ? r.size : -1, r.kept};
            if (lv == level) { rebuildList(); refreshSummary(); }
        });
        std::atomic<int> *cur = &curLevel;
        w->setFuture(QtConcurrent::run(&estPool, [src = it.src, lv = level, cur] {
            if (cur->load() != lv) { Converter::Result sk; sk.error = "skipped"; return sk; }   // slider moved meanwhile
            return Converter::estimate(src, lv);
        }));
    }
}

void MainWindow::refreshSummary() {
    if (working || showRunMsg) return;
    if (items.isEmpty()) { status->clear(); return; }
    qint64 tot = 0, orig = 0;
    bool all = true;
    for (const Item &i : items) {
        orig += i.orig;
        const auto it = i.est.constFind(level);
        if (it == i.est.constEnd()) all = false;
        else if (it->size >= 0) tot += it->size;
    }
    status->setText(all ? T("est_total", sz(tot), sz(orig)) : T("est_wait"));
}

void MainWindow::rebuildList() {
    const int scroll = list->verticalScrollBar()->value();
    list->clear();
    hint->setVisible(items.isEmpty());
    list->setVisible(!items.isEmpty());
    static const char *ST[] = {"", "⏳", "✅", "⏭", "⚠️"};
    for (const Item &it : items) {
        auto *li = new QListWidgetItem(list);
        li->setSizeHint(QSize(0, 74));
        auto *w = new QWidget;
        auto *h = new QHBoxLayout(w);
        h->setContentsMargins(8, 6, 10, 6);
        auto *th = new QLabel;
        th->setFixedSize(52, 52);
        th->setPixmap(it.thumb.scaled(52, 52, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        const QFileInfo fi(it.src);

        QString dest;
        if (it.status == 2) {
            dest = "→ " + it.savedAs + " · " + T("saved", sz(it.savedSize));
        } else {
            dest = "→ " + fi.completeBaseName() + "_" + QString::number(level) + Converter::defaultExt(it.src) + " · ";
            const auto e = it.est.constFind(level);
            if (e == it.est.constEnd()) dest += T("calc");
            else if (e->size < 0) dest += T("no_est");
            else if (e->kept) dest += T("stay", sz(it.orig));
            else dest += T("est_item", sz(e->size), sz(it.orig));
        }
        if (!it.note.isEmpty()) dest += " · " + it.note;

        auto *name = new ElidedLabel(fi.fileName());
        name->setObjectName("nameLbl");
        auto *dst = new ElidedLabel(dest);
        dst->setObjectName("destLbl");
        auto *tv = new QVBoxLayout;
        tv->setSpacing(2);
        tv->addWidget(name);
        tv->addWidget(dst);
        auto *st = new QLabel(QString::fromUtf8(ST[it.status]));
        st->setFixedWidth(28);
        auto *x = new QToolButton;
        x->setText("✕");
        x->setEnabled(!working);
        x->setCursor(Qt::PointingHandCursor);
        connect(x, &QToolButton::clicked, this, [this, p = it.src] {
            // defer: the list (and this very button) is rebuilt
            QMetaObject::invokeMethod(this, [this, p] {
                items.removeIf([&](const Item &i) { return i.src == p; });
                showRunMsg = false;
                retranslate();
                rebuildList();
            }, Qt::QueuedConnection);
        });
        h->addWidget(th);
        h->addLayout(tv, 1);
        h->addWidget(st);
        h->addWidget(x);
        list->setItemWidget(li, w);
    }
    list->verticalScrollBar()->setValue(scroll);
}

void MainWindow::browse() {
    const QStringList f = QFileDialog::getOpenFileNames(
        this, T("choose_images"), QString(),
        "Images (*.jpg *.jpeg *.png *.webp *.avif *.gif *.bmp *.tif *.tiff *.svg *.heic *.heif)");
    addFiles(f);
}

void MainWindow::chooseOutDir() {
    const QString d = QFileDialog::getExistingDirectory(this, T("out_folder"), outDir);
    if (!d.isEmpty()) outDir = d;
    retranslate();
}

static QString uniquePath(const QString &path) {
    if (!QFileInfo::exists(path)) return path;
    const QFileInfo fi(path);
    for (int n = 1;; ++n) {
        const QString c = fi.absolutePath() + "/" + fi.completeBaseName() + " (" + QString::number(n) + ")." + fi.suffix();
        if (!QFileInfo::exists(c)) return c;
    }
}

void MainWindow::runAll() {
    if (working) return;
    if (items.isEmpty()) { status->setText(T("none")); return; }
    const bool toAll = allBox->isChecked() && !outDir.isEmpty();

    working = true;
    showRunMsg = true;
    okBtn->setEnabled(false);
    browseBtn->setEnabled(false);
    clearBtn->setEnabled(false);
    status->setText(T("busy"));
    int done = 0, skip = 0, err = 0;

    // Always work from the original files, so any image can be converted again at another level.
    for (int i = 0; i < items.size(); ++i) {
        items[i].status = 1;
        items[i].note.clear();
        rebuildList();
        const QString src = items[i].src;
        const QFileInfo fi(src);
        const QString ext = Converter::defaultExt(src);
        const QString defName = fi.completeBaseName() + "_" + QString::number(level) + ext;
        QString dst;
        if (toAll) dst = uniquePath(outDir + "/" + defName);
        else if (qEnvironmentVariableIsSet("RONTO_TEST_OUTDIR")) dst = qEnvironmentVariable("RONTO_TEST_OUTDIR") + "/" + defName;   // automated tests only
        else dst = QFileDialog::getSaveFileName(this, T("save_title") + " – " + fi.fileName(),
                                                fi.absolutePath() + "/" + defName, Converter::saveFilter());
        if (dst.isEmpty()) { items[i].status = 3; ++skip; rebuildList(); continue; }
        if (QFileInfo(dst).suffix().isEmpty()) dst += ext;

        QFutureWatcher<Converter::Result> w;
        QEventLoop loop;
        connect(&w, &QFutureWatcher<Converter::Result>::finished, &loop, &QEventLoop::quit);
        const int lv = level;
        w.setFuture(QtConcurrent::run([src, dst, lv] { return Converter::run(src, dst, lv); }));
        loop.exec();
        const Converter::Result r = w.result();
        if (r.ok) {
            items[i].status = 2;
            items[i].savedAs = QFileInfo(dst).fileName();
            items[i].savedSize = r.size;
            if (r.kept) items[i].note = T("kept");
            ++done;
        } else {
            items[i].status = 4;
            items[i].note = r.error;
            ++err;
        }
        rebuildList();
    }
    working = false;
    okBtn->setEnabled(true);
    browseBtn->setEnabled(true);
    clearBtn->setEnabled(true);
    QString msg = T("done", QString::number(done));
    if (skip) msg += T("done_skipped", QString::number(skip));
    if (err) msg += T("done_failed", QString::number(err));
    status->setText(msg);
    rebuildList();
}
