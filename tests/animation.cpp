/* SPDX-License-Identifier: Apache-2.0 */
#include <QtTest>
#include <QFile>
#include <QImageReader>
#include <QTemporaryDir>
#include "qiteanimation.h"

class AnimationTest final : public QObject {
    Q_OBJECT
private slots:
    void sharedFramesAndLifetime()
    {
        if (!QImageReader::supportedImageFormats().contains("gif"))
            QSKIP("GIF plugin unavailable");
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QFile file(dir.filePath(QStringLiteral("test.gif")));
        const auto bytes = QByteArray::fromBase64(
            "R0lGODlhEAAQAIEAAP8AAAAAAAAAAAAAACH/C05FVFNDQVBFMi4wAwEAAAAh+QQAHgAAACwAAAAAEAAQAAAIHQABCBxIsKDBgwgTKlzIsKHDhxAjSpxIsaLFgQEBACH5BAEeAAEALAAAAAAQABAAgQCAAAAAAAAAAAAAAAgdAAEIHEiwoMGDCBMqXMiwocOHECNKnEixosWBAQEAOw==");
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(bytes), qint64(bytes.size()));
        file.close();
        auto &scheduler = ITEAnimationScheduler::instance();
        QObject first, second, third;
        int firstFrames = 0, secondFrames = 0, thirdFrames = 0;
        bool visible = true;
        const auto a = scheduler.subscribe(file.fileName(), "gif", QSize(16, 16), &first,
                                           [&] { ++firstFrames; });
        const auto b = scheduler.subscribe(file.fileName(), "gif", QSize(16, 16), &second,
                                           [&] { ++secondFrames; });
        const auto c = scheduler.subscribe(file.fileName(), "gif", QSize(8, 8), &third,
                                           [&] { ++thirdFrames; }, [&] { return visible; });
        QVERIFY(a && b && c);
        QCOMPARE(scheduler.activeAnimationCount(), 1);
        QCOMPARE(scheduler.cachedPixmapCount(), 2);
        QCOMPARE(scheduler.subscriptionCount(), 3);
        QCOMPARE(scheduler.pixmap(a).cacheKey(), scheduler.pixmap(b).cacheKey());
        QCOMPARE(scheduler.pixmap(a).toImage().pixelColor(0, 0), QColor(Qt::red));
        QTRY_VERIFY(firstFrames > 0);
        QCOMPARE(firstFrames, secondFrames);
        QCOMPARE(firstFrames, thirdFrames);
        QCOMPARE(scheduler.pixmap(a).cacheKey(), scheduler.pixmap(b).cacheKey());
        QVERIFY(scheduler.pixmap(a).toImage().pixelColor(0, 0).green() > 0);

        visible = false;
        QTRY_COMPARE(scheduler.subscriptionCount(), 2);
        QCOMPARE(scheduler.cachedPixmapCount(), 1);
        QVERIFY(scheduler.pixmap(c).isNull());
        scheduler.unsubscribe(a);
        QCOMPARE(scheduler.cachedPixmapCount(), 1);
        scheduler.unsubscribe(b);
        QCOMPARE(scheduler.activeAnimationCount(), 0);
        QCOMPARE(scheduler.cachedPixmapCount(), 0);
        QCOMPARE(scheduler.subscriptionCount(), 0);

        auto *owner = new QObject;
        const auto temporary = scheduler.subscribe(file.fileName(), "gif", QSize(16, 16),
                                                    owner, [] {});
        QVERIFY(temporary);
        delete owner;
        QCOMPARE(scheduler.activeAnimationCount(), 0);
        QCOMPARE(scheduler.cachedPixmapCount(), 0);
    }
};
QTEST_MAIN(AnimationTest)
#include "animation.moc"
