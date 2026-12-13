#ifndef GAMEWIDGET_H
#define GAMEWIDGET_H

#include "game.h"
#include <QElapsedTimer>
#include <QPixmap>
#include <QRect>
#include <QSet>
#include <QTimer>
#include <QWidget>
#include <memory>
#include <vector>

class QFocusEvent;
class QKeyEvent;
class QPaintEvent;
class QResizeEvent;
namespace Ui { class GameWidget; }

class GameWidget : public QWidget {
public:
    explicit GameWidget(QWidget *parent = nullptr);
    ~GameWidget() override;

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    struct FormItem {
        QWidget *widget;
        QRect designRect;
        int designFontPx;
    };

    void showOptions();
    void showFeedback();
    void startRound();
    void togglePause();
    void syncScreen();
    void tick();
    void updateHud();
    void fitBoard();
    Input input() const;

    std::unique_ptr<Ui::GameWidget> ui;
    Game game;
    QTimer timer;
    QElapsedTimer playClock;
    qint64 previousTickMs = 0;
    QSet<int> heldKeys;
    int bestScore = 0;
    QRect board;
    std::vector<FormItem> formItems;
    QPixmap background, border, playerArt, enemyArt, bulletArt, beaconArt, hitArt;
};

#endif
