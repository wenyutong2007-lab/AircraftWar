#include "gamewidget.h"
#include "ui_gamewidget.h"
#include "ui_options.h"
#include "ui_feedback.h"
#include <QDialog>
#include <QDateTime>
#include <QDir>
#include <QMessageBox>
#include <QSaveFile>
#include <QStandardPaths>
#include <QUuid>

#include <QFile>
#include <QFocusEvent>
#include <QGraphicsDropShadowEffect>
#include <QIcon>
#include <QImage>
#include <QKeyEvent>
#include <QPainter>
#include <QResizeEvent>
#include <QSettings>
#include <algorithm>
#include <limits>

namespace {
QPixmap loadArt(const QString &name, bool transparent = true)
{
    const QString path = QStringLiteral(":/art/") + name + QStringLiteral(".png");
    QImage image(path);
    if (image.isNull())
        qFatal("Missing game resource: %s", qPrintable(path));
    if (!transparent)
        return QPixmap::fromImage(image);

    // A 的像素素材自带深蓝底。加载时去掉底色，星点就能透过精灵的空白部分。
    image = image.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < image.height(); ++y) {
        auto *line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const QRgb p = line[x];
            if (qRed(p) <= 14 && qGreen(p) <= 14 && qAbs(qBlue(p) - 36) <= 16)
                line[x] = qRgba(0, 0, 0, 0);
        }
    }
    return QPixmap::fromImage(image);
}

void drawSprite(QPainter &painter, const QPixmap &image, Point center, int width, int height)
{
    const QRectF destination(center.x - width / 2.0, center.y - height / 2.0,
                             width, height);
    painter.drawPixmap(destination, image, QRectF(image.rect()));
}

QString scoreText(int score)
{
    return QString::number(score).rightJustified(4, QLatin1Char('0'));
}

bool battleKey(int key)
{
    static const QSet<int> keys{Qt::Key_Left, Qt::Key_Right, Qt::Key_Up, Qt::Key_Down,
                                Qt::Key_A, Qt::Key_D, Qt::Key_W, Qt::Key_S,
                                Qt::Key_Space, Qt::Key_E};
    return keys.contains(key);
}
}

GameWidget::GameWidget(QWidget *parent)
    : QWidget(parent), ui(std::make_unique<Ui::GameWidget>())
{
    ui->setupUi(this);
    setMinimumSize(560, 350);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);

    background = loadArt(QStringLiteral("background"), false);
    border = loadArt(QStringLiteral("border"));
    playerArt = loadArt(QStringLiteral("player"));
    enemyArt = loadArt(QStringLiteral("enemy"));
    bulletArt = loadArt(QStringLiteral("bullet"));
    beaconArt = loadArt(QStringLiteral("beacon"));
    hitArt = loadArt(QStringLiteral("hit"));
    setWindowIcon(QIcon(playerArt));
    QFile style(QStringLiteral(":/ui/theme.qss"));
    if (style.open(QIODevice::ReadOnly))
        setStyleSheet(QString::fromUtf8(style.readAll()));
    ui->pauseLayer->setAttribute(Qt::WA_StyledBackground);
    for (QLabel *title : {ui->titleLabel, ui->pauseTitle, ui->overTitle}) {
        auto *shadow = new QGraphicsDropShadowEffect(title);
        shadow->setBlurRadius(0);
        shadow->setOffset(3, 4);
        shadow->setColor(QColor("#8b396c"));
        title->setGraphicsEffect(shadow);
    }

    // Designer 中按 1440 × 900 排版。记录原始尺寸，缩放窗口时按钮和绘图一起缩放。
    for (QWidget *item : ui->pages->findChildren<QWidget *>()) {
        if (ui->pages->indexOf(item) >= 0)
            continue; // 三张页面的尺寸由 QStackedWidget 管理
        const bool textItem = qobject_cast<QLabel *>(item) || qobject_cast<QPushButton *>(item);
        const int fontPx = textItem ? qRound(item->font().pointSizeF() * 96.0 / 72.0) : 0;
        formItems.push_back({item, item->geometry(), fontPx});
    }
    fitBoard();

    bestScore = QSettings().value(QStringLiteral("records/bestScore"), 0).toInt();
    QSettings saved;
    game.setOptions({saved.value("play/difficulty", 1).toInt(),
                     saved.value("play/movement", 1).toInt(),
                     saved.value("play/fireRate", 1).toInt()});
    connect(ui->optionsButton, &QPushButton::clicked, this, &GameWidget::showOptions);
    connect(ui->feedbackButton, &QPushButton::clicked, this, &GameWidget::showFeedback);
    timer.setTimerType(Qt::PreciseTimer);
    timer.setInterval(16);
    connect(&timer, &QTimer::timeout, this, &GameWidget::tick);
    connect(ui->startButton, &QPushButton::clicked, this, &GameWidget::startRound);
    connect(ui->againButton, &QPushButton::clicked, this, &GameWidget::startRound);
    connect(ui->restartButton, &QPushButton::clicked, this, &GameWidget::startRound);
    connect(ui->pauseButton, &QPushButton::clicked, this, &GameWidget::togglePause);
    connect(ui->resumeButton, &QPushButton::clicked, this, &GameWidget::togglePause);
    auto toMenu = [this] {
        game.returnToMenu();
        syncScreen();
    };
    connect(ui->menuButton, &QPushButton::clicked, this, toMenu);
    connect(ui->exitButton, &QPushButton::clicked, this, toMenu);
    syncScreen();
}

GameWidget::~GameWidget() = default;

void GameWidget::fitBoard()
{
    if (formItems.empty())
        return;
    const double scale = std::min(width() / double(Game::Width), height() / double(Game::Height));
    const QSize size(qRound(Game::Width * scale), qRound(Game::Height * scale));
    board = QRect(QPoint((width() - size.width()) / 2, (height() - size.height()) / 2), size);
    ui->pages->setGeometry(board);
    for (const FormItem &item : formItems) {
        const QRect r = item.designRect;
        item.widget->setGeometry(qRound(r.x() * scale), qRound(r.y() * scale),
                                 qRound(r.width() * scale), qRound(r.height() * scale));
        if (item.designFontPx > 0) {
            QFont font = item.widget->font();
            font.setPixelSize(qMax(1, qRound(item.designFontPx * scale)));
            item.widget->setFont(font);
        }
    }
}

void GameWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    fitBoard();
}

void GameWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor("#070615"));
    if (board.isEmpty())
        return;
    p.setViewport(board);
    p.setWindow(0, 0, Game::Width, Game::Height);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    p.drawPixmap(0, 0, background);
    if (game.screen() == Screen::Menu)
        drawSprite(p, playerArt, {720, 159}, 132, 138);
    if (game.screen() == Screen::Playing || game.screen() == Screen::Paused) {
        for (Point enemy : game.enemies())
            drawSprite(p, enemyArt, enemy, Game::EnemyWidth, Game::EnemyHeight);
        if (game.beaconMs() > 0)
            drawSprite(p, beaconArt, game.beacon(), 86, 90);
        for (Point shot : game.bullets())
            drawSprite(p, bulletArt, shot, Game::BulletWidth, Game::BulletHeight);
        drawSprite(p, playerArt, game.player(), Game::PlayerWidth, Game::PlayerHeight);
        for (const HitEffect &fx : game.effects()) {
            p.setOpacity(fx.remainingMs / double(Game::EffectDurationMs));
            drawSprite(p, hitArt, fx.position, 78, 75);
        }
        p.setOpacity(1);
    }
    p.drawPixmap(0, 0, border);
}

void GameWidget::startRound()
{
    game.startRound();
    syncScreen();
}

void GameWidget::togglePause()
{
    if (game.screen() == Screen::Playing) {
        tick(); // 先结算到点击暂停的这一刻
        if (game.screen() != Screen::Playing)
            return;
        game.pause();
    } else if (game.screen() == Screen::Paused) {
        game.resume();
    } else {
        return;
    }
    syncScreen();
}

void GameWidget::syncScreen()
{
    timer.stop();
    heldKeys.clear();
    const Screen state = game.screen();
    ui->pauseLayer->setVisible(state == Screen::Paused);
    ui->pauseButton->setVisible(state == Screen::Playing);
    switch (state) {
    case Screen::Menu:
        ui->pages->setCurrentWidget(ui->menuPage);
        break;
    case Screen::Playing:
        ui->pages->setCurrentWidget(ui->playPage);
        playClock.start();
        previousTickMs = 0;
        timer.start();
        break;
    case Screen::Paused:
        ui->pages->setCurrentWidget(ui->playPage);
        ui->pauseLayer->raise();
        break;
    case Screen::GameOver: {
        ui->pages->setCurrentWidget(ui->overPage);
        QSettings settings;
        bestScore = std::max({bestScore, game.score(),
                              settings.value(QStringLiteral("records/bestScore"), 0).toInt()});
        settings.setValue(QStringLiteral("records/bestScore"), bestScore);
        ui->roundValue->setText(scoreText(game.score()));
        ui->bestValue->setText(scoreText(bestScore));
        break;
    }
    }
    setFocus(Qt::OtherFocusReason);
    updateHud();
    update();
}

Input GameWidget::input() const
{
    return {heldKeys.contains(Qt::Key_Left) || heldKeys.contains(Qt::Key_A),
            heldKeys.contains(Qt::Key_Right) || heldKeys.contains(Qt::Key_D),
            heldKeys.contains(Qt::Key_Up) || heldKeys.contains(Qt::Key_W),
            heldKeys.contains(Qt::Key_Down) || heldKeys.contains(Qt::Key_S),
            heldKeys.contains(Qt::Key_Space)};
}

void GameWidget::tick()
{
    if (game.screen() != Screen::Playing)
        return;
    const qint64 now = playClock.elapsed();
    const qint64 elapsed = now - previousTickMs;
    previousTickMs = now;
    game.advance(int(qMin<qint64>(elapsed, (std::numeric_limits<int>::max)())), input());
    if (game.screen() == Screen::GameOver) {
        syncScreen();
        return;
    }
    updateHud();
    update();
}

void GameWidget::updateHud()
{
    ui->scoreLabel->setText(QStringLiteral("SCORE ") + scoreText(game.score()));
    QString status;
    if (game.beaconMs() > 0) {
        const int tenths = (game.beaconMs() + 99) / 100;
        status = QStringLiteral("BEACON %1s").arg(tenths / 10.0, 0, 'f', 1);
    } else if (game.energy() == Game::EnergyNeeded) {
        status = QStringLiteral("BEACON 3/3  [E] DEPLOY");
    } else {
        status = QStringLiteral("BEACON %1/%2").arg(game.energy()).arg(Game::EnergyNeeded);
    }
    ui->beaconLabel->setText(status);
}

void GameWidget::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();
    if (key == Qt::Key_Escape && (game.screen() == Screen::Playing || game.screen() == Screen::Paused)) {
        if (!event->isAutoRepeat())
            togglePause();
        event->accept();
        return;
    }
    if (game.screen() == Screen::Playing && battleKey(key)) {
        if (!event->isAutoRepeat() && !heldKeys.contains(key)) {
            tick();
            if (game.screen() == Screen::Playing) {
                heldKeys.insert(key);
                if (key == Qt::Key_E)
                    game.deployBeacon();
                if (key == Qt::Key_Space)
                    game.fire();
                updateHud();
                update();
            }
        }
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void GameWidget::keyReleaseEvent(QKeyEvent *event)
{
    if (game.screen() == Screen::Playing && battleKey(event->key())) {
        if (!event->isAutoRepeat()) {
            tick();
            heldKeys.remove(event->key());
        }
        event->accept();
        return;
    }
    QWidget::keyReleaseEvent(event);
}

void GameWidget::focusOutEvent(QFocusEvent *event)
{
    heldKeys.clear();
    QWidget::focusOutEvent(event);
}

void GameWidget::showOptions()
{
    if (game.screen() != Screen::Paused)
        return;
    QDialog dialog(this);
    Ui::Options form;
    form.setupUi(&dialog);
    const GameOptions current = game.options();
    form.difficulty->setCurrentIndex(current.difficulty);
    form.movement->setCurrentIndex(current.movement);
    form.fireRate->setCurrentIndex(current.fireRate);
    connect(form.defaults, &QPushButton::clicked, &dialog, [&] {
        form.difficulty->setCurrentIndex(1);
        form.movement->setCurrentIndex(1);
        form.fireRate->setCurrentIndex(1);
    });
    connect(form.cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(form.save, &QPushButton::clicked, &dialog, [&] {
        GameOptions next{form.difficulty->currentIndex(), form.movement->currentIndex(),
                         form.fireRate->currentIndex()};
        QSettings settings;
        settings.setValue("play/difficulty", next.difficulty);
        settings.setValue("play/movement", next.movement);
        settings.setValue("play/fireRate", next.fireRate);
        settings.sync();
        game.setOptions(next);
        if (settings.status() != QSettings::NoError)
            QMessageBox::warning(&dialog, tr("Options"), tr("Applied for this session only. Could not save preferences."));
        dialog.accept();
    });
    dialog.exec();
    setFocus();
}

void GameWidget::showFeedback()
{
    if (game.screen() != Screen::Paused)
        return;
    QDialog dialog(this);
    Ui::Feedback form;
    form.setupUi(&dialog);
    connect(form.cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
    connect(form.message, &QPlainTextEdit::textChanged, &dialog, [&] {
        form.save->setEnabled(!form.message->toPlainText().trimmed().isEmpty());
    });
    connect(form.save, &QPushButton::clicked, &dialog, [&] {
        const QString message = form.message->toPlainText().trimmed();
        if (message.isEmpty())
            return;
        const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        const QString folder = QDir(docs).filePath("AircraftWar/Feedback");
        if (docs.isEmpty() || !QDir().mkpath(folder)) {
            QMessageBox::warning(&dialog, tr("Feedback"), tr("Cannot create the feedback folder in Documents."));
            return;
        }
        const QDateTime now = QDateTime::currentDateTime();
        const QString name = now.toString("'Feedback_'yyyyMMdd_HHmmss_zzz")
                           + "_" + QUuid::createUuid().toString(QUuid::WithoutBraces) + ".txt";
        const QString path = QDir(folder).filePath(name);
        QSaveFile file(path);
        const QByteArray data = QStringLiteral("AircraftWar | %1\r\nScore: %2\r\n\r\n")
                                    .arg(now.toString(Qt::ISODate)).arg(game.score()).toUtf8()
                              + message.toUtf8() + "\r\n";
        if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
            QMessageBox::warning(&dialog, tr("Save failed"), file.errorString());
            return;
        }
        QMessageBox::information(&dialog, tr("Feedback saved"),
                                 tr("Saved locally to\n%1").arg(QDir::toNativeSeparators(path)));
        dialog.accept();
    });
    dialog.exec();
    setFocus();
}
