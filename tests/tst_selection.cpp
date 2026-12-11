#include <QtTest>
#include "core/SelectionModel.h"

class TestSelection : public QObject {
    Q_OBJECT
    SelectionModel* m = nullptr;
    void click(QPoint p) { m->press(p); m->release(p); }
    void drag(QPoint a, QPoint b) { m->press(a); m->move((a + b) / 2); m->move(b); m->release(b); }
private slots:
    void init()
    {
        delete m;
        m = new SelectionModel;
        m->setScreens({QRect(0, 0, 1920, 1080), QRect(1920, 0, 1280, 1024)});
        // topmost first: window 0 overlaps window 1
        m->setWindows({{QRect(100, 100, 400, 300), 0}, {QRect(300, 200, 800, 600), 1}});
    }
    void clickSnapsToTopmostWindow()
    {
        click(QPoint(350, 250)); // inside both; window 0 is on top
        QCOMPARE(m->state(), SelectionModel::State::Selected);
        QCOMPARE(m->selection(), QRect(100, 100, 400, 300));
        QCOMPARE(m->selectedWindow(), 0);
    }
    void clickOnEmptySnapsToScreen()
    {
        click(QPoint(2500, 900));
        QCOMPARE(m->selection(), QRect(1920, 0, 1280, 1024));
        QCOMPARE(m->selectedWindow(), -1);
    }
    void dragMakesRect()
    {
        drag(QPoint(600, 500), QPoint(200, 150)); // right-to-left, bottom-to-top
        QCOMPARE(m->selection(), QRect(QPoint(200, 150), QPoint(600, 500)));
        QCOMPARE(m->selectedWindow(), -1);
    }
    void smallJitterIsClick()
    {
        m->press(QPoint(350, 250));
        m->move(QPoint(352, 251));
        m->release(QPoint(352, 251));
        QCOMPARE(m->selection(), QRect(100, 100, 400, 300));
    }
    void moveKeepsSize()
    {
        click(QPoint(150, 150));
        m->press(QPoint(300, 250)); // inside
        m->move(QPoint(350, 270));
        m->release(QPoint(350, 270));
        QCOMPARE(m->selection(), QRect(150, 120, 400, 300));
        QCOMPARE(m->state(), SelectionModel::State::Selected);
    }
    void resizeFromCorner()
    {
        click(QPoint(150, 150)); // 100,100 400x300 -> bottomRight 499,399
        QCOMPARE(m->handleAt(QPoint(499, 399)), SelectionModel::BottomRight);
        m->press(QPoint(499, 399));
        m->move(QPoint(599, 449));
        m->release(QPoint(599, 449));
        QCOMPARE(m->selection(), QRect(100, 100, 500, 350));
    }
    void pressOutsideStartsNew()
    {
        click(QPoint(150, 150));
        drag(QPoint(1500, 900), QPoint(1600, 1000));
        QCOMPARE(m->selection(), QRect(QPoint(1500, 900), QPoint(1600, 1000)));
    }
    void clampedToScreens()
    {
        drag(QPoint(3000, 900), QPoint(4000, 2000));
        QCOMPARE(m->selection(), QRect(QPoint(3000, 900), QPoint(3199, 1079)).intersected(QRect(0, 0, 3200, 1080)));
    }
    void hoverRectTracksWindow()
    {
        m->move(QPoint(700, 600));
        QCOMPARE(m->hoverRect(), QRect(300, 200, 800, 600));
        m->move(QPoint(150, 150));
        QCOMPARE(m->hoverRect(), QRect(100, 100, 400, 300));
    }
};

QTEST_GUILESS_MAIN(TestSelection)
#include "tst_selection.moc"
