// Essais du socle d'Eiga : lecture de ffprobe, arguments ffmpeg (sans lancer ffmpeg),
// puis vraie coupe et vrai assemblage de petites vidéos générées (x264, EIGA_ENCODER=software).
#include "exporter.h"
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class EigaTest : public QObject {
    Q_OBJECT
private:
    static Media::Probe make(int w, int h, double duration, int rotation = 0, bool audio = true) {
        Media::Probe p;
        p.ok = true; p.width = w; p.height = h; p.duration = duration; p.rotation = rotation; p.audio = audio; p.fps = 30;
        return p;
    }
    static bool generate(const QString &path, const QString &size, double seconds, bool audio) {
        QStringList args{"-v", "error", "-nostdin", "-y", "-f", "lavfi", "-i", QStringLiteral("testsrc2=s=%1:r=25:d=%2").arg(size).arg(seconds)};
        if (audio) args << "-f" << "lavfi" << "-i" << QStringLiteral("sine=f=440:d=%1").arg(seconds) << "-c:a" << "aac";
        args << "-c:v" << "libx264" << "-preset" << "ultrafast" << "-pix_fmt" << "yuv420p" << "-shortest" << path;
        return QProcess::execute("ffmpeg", args) == 0;
    }

private slots:
    void probeJson() {
        const QByteArray json = R"({"streams":[
            {"codec_type":"video","codec_name":"hevc","width":1920,"height":1080,"avg_frame_rate":"30000/1001",
             "side_data_list":[{"side_data_type":"Display Matrix","rotation":-90}]},
            {"codec_type":"audio","codec_name":"aac","channels":2},
            {"codec_type":"video","codec_name":"mjpeg","width":320,"height":240,"disposition":{"attached_pic":1}}],
            "format":{"duration":"12.480000","bit_rate":"20000000","format_long_name":"QuickTime / MOV",
                      "tags":{"creation_time":"2026-12-20T14:03:12.000000Z"}}})";
        const Media::Probe p = Media::parseProbe(json);
        QVERIFY(p.ok);
        QCOMPARE(p.rotation, 90);
        QCOMPARE(p.display(), QSize(1080, 1920));
        QCOMPARE(p.videoCodec, QString("hevc"));
        QVERIFY(qAbs(p.fps - 29.97) < 0.01);
        QVERIFY(p.audio);
        QCOMPARE(p.audioChannels, 2);
        QCOMPARE(p.duration, 12.48);
        QVERIFY(p.created.isValid());
        QVERIFY(!Media::parseProbe("{}").ok);
        QCOMPARE(Media::parseProbe(R"({"streams":[{"codec_type":"video","width":4,"height":4,"tags":{"rotate":"270"}}]})").rotation, 270);
    }

    void labels() {
        QCOMPARE(Media::durationLabel(7.9), QString("0:07"));
        QCOMPARE(Media::durationLabel(65), QString("1:05"));
        QCOMPARE(Media::durationLabel(3723), QString("1:02:03"));
        QCOMPARE(Media::codecLabel("h264"), QString("H.264"));
        QVERIFY(Media::isVideo("/a/b/Film.MKV"));
        QVERIFY(!Media::isVideo("/a/b/photo.jpg"));
    }

    void sizes() {
        const Media::Probe p = make(1920, 1080, 10);
        VideoEdit::Edit e;
        QVERIFY(e.isNoop(p));
        QCOMPARE(VideoEdit::outputSize(p, e), QSize(1920, 1080));
        e.rotation = 90;
        QCOMPARE(VideoEdit::outputSize(p, e), QSize(1080, 1920));
        e.crop = QRectF(0.25, 0.25, 0.5, 0.5);
        QCOMPARE(VideoEdit::outputSize(p, e), QSize(540, 960));
        e.crop = {};
        e.rotation = 0;
        e.height = 720;
        QCOMPARE(VideoEdit::outputSize(p, e), QSize(1280, 720));
        e.height = 2160;  // jamais agrandie
        QCOMPARE(VideoEdit::outputSize(p, e), QSize(1920, 1080));
        // Portrait : « 720p » = petit côté.
        const Media::Probe phone = make(1920, 1080, 10, 90);
        VideoEdit::Edit small;
        small.height = 720;
        QCOMPARE(VideoEdit::outputSize(phone, small), QSize(720, 1280));
        VideoEdit::Edit mute;
        mute.mute = true;
        QVERIFY(!mute.isNoop(p));
        QVERIFY(mute.isNoop(make(1920, 1080, 10, 0, false)));
    }

    void arguments() {
        const Media::Probe p = make(1920, 1080, 10);
        VideoEdit::Edit e;
        e.start = 2; e.end = 5; e.mirror = true; e.rotation = 270; e.crop = QRectF(0, 0, 1, 0.5); e.height = 480; e.mute = true;
        const QStringList a = VideoEdit::editArgs("/in.mov", p, e, VideoEdit::Encoder::Vaapi, "/out.mp4.part");
        QCOMPARE(a.at(a.indexOf("-ss") + 1), QString("2.000"));
        QVERIFY(a.indexOf("-ss") < a.indexOf("-i"));
        QCOMPARE(a.at(a.indexOf("-t") + 1), QString("3.000"));
        QCOMPARE(a.at(a.indexOf("-vf") + 1), QString("hflip,transpose=cclock,crop=1080:960:0:0,scale=540:480:flags=lanczos,format=nv12,hwupload"));
        QVERIFY(a.contains("-an"));
        QVERIFY(a.contains("h264_vaapi"));
        QVERIFY(a.contains("-vaapi_device"));
        QCOMPARE(a.last(), QString("/out.mp4.part"));
        VideoEdit::Edit trim;
        trim.start = 1;
        const QStringList b = VideoEdit::editArgs("/in.mov", p, trim, VideoEdit::Encoder::Software, "/o");
        QCOMPARE(b.at(b.indexOf("-vf") + 1), QString("format=yuv420p"));
        QVERIFY(b.contains("libx264"));
        QVERIFY(!b.contains("-t"));
        QVERIFY(b.contains("0:a:0"));

        const QList<VideoEdit::Clip> clips{{"/a.mp4", make(1280, 720, 4)}, {"/b.mp4", make(1920, 1080, 3, 90, false)}};
        QCOMPARE(VideoEdit::concatSize(clips, 0), QSize(1920, 1080));
        QCOMPARE(VideoEdit::concatSize(clips, 720), QSize(1280, 720));
        const QStringList c = VideoEdit::concatArgs(clips, 0, VideoEdit::Encoder::Software, "/o");
        const QString graph = c.at(c.indexOf("-filter_complex") + 1);
        QVERIFY(graph.contains("anullsrc=r=48000:cl=stereo,atrim=duration=3.000[a1]"));
        QVERIFY(graph.contains("[v0][a0][v1][a1]concat=n=2:v=1:a=1[v][a]"));
        QVERIFY(graph.contains("pad=1920:1080"));
    }

    void names() {
        QTemporaryDir dir;
        QCOMPARE(QFileInfo(VideoEdit::freeName(dir.path(), "Été", "modifiée")).fileName(), QString("Été (modifiée).mp4"));
        QFile(dir.filePath("Été (modifiée).mp4")).open(QIODevice::WriteOnly);
        QCOMPARE(QFileInfo(VideoEdit::freeName(dir.path(), "Été", "modifiée")).fileName(), QString("Été (modifiée 2).mp4"));
    }

    // Vrais fichiers : coupe recadrée, puis assemblage avec une vidéo sans son.
    void exportForReal() {
        if (QStandardPaths::findExecutable("ffmpeg").isEmpty()) QSKIP("ffmpeg absent");
        QTemporaryDir dir;
        const QString a = dir.filePath("a.mp4"), b = dir.filePath("b.mkv");
        QVERIFY(generate(a, "320x240", 3, true));
        QVERIFY(generate(b, "240x320", 2, false));
        const Media::Probe pa = Media::probe(a);
        QVERIFY(pa.ok);
        QVERIFY(pa.audio);
        QVERIFY(qAbs(pa.duration - 3) < 0.2);
        QVERIFY(!Media::frame(a, 1, 64).isNull());

        Exporter exporter;
        QSignalSpy finished(&exporter, &Exporter::finished);
        QCOMPARE(exporter.exportEdit(a, {{"start", 0.5}, {"end", 2.0}, {"crop", QVariantMap{{"x", 0}, {"y", 0}, {"width", 0.5}, {"height", 1}}}}),
                 QString());
        QVERIFY(exporter.running());
        QVERIFY(finished.wait(60000));
        QVERIFY2(finished.first().at(0).toBool(), qPrintable(finished.first().at(2).toString()));
        const QString edited = finished.first().at(1).toString();
        QCOMPARE(QFileInfo(edited).fileName(), QString("a (modifiée).mp4"));
        const Media::Probe pe = Media::probe(edited);
        QCOMPARE(pe.display(), QSize(160, 240));
        QVERIFY2(qAbs(pe.duration - 1.5) < 0.15, qPrintable(QString::number(pe.duration)));
        QVERIFY(pe.audio);

        finished.clear();
        QCOMPARE(exporter.assemble({a, b}, 0), QString());
        QVERIFY(finished.wait(60000));
        QVERIFY2(finished.first().at(0).toBool(), qPrintable(finished.first().at(2).toString()));
        const Media::Probe pj = Media::probe(finished.first().at(1).toString());
        QCOMPARE(pj.display(), QSize(320, 240));
        QVERIFY2(qAbs(pj.duration - 5) < 0.25, qPrintable(QString::number(pj.duration)));
        QVERIFY(pj.audio);

        // Vidéo de téléphone (rotation dans les métadonnées) : recadrage dans l'image affichée.
        const QString phone = dir.filePath("telephone.mp4");
        QCOMPARE(QProcess::execute("ffmpeg", {"-v", "error", "-nostdin", "-y", "-display_rotation:v:0", "-90", "-i", a, "-c", "copy", phone}), 0);
        QCOMPARE(Media::probe(phone).display(), QSize(240, 320));
        finished.clear();
        QCOMPARE(exporter.exportEdit(phone, {{"crop", QVariantMap{{"x", 0}, {"y", 0.5}, {"width", 1}, {"height", 0.5}}}}), QString());
        QVERIFY(finished.wait(60000));
        QVERIFY2(finished.first().at(0).toBool(), qPrintable(finished.first().at(2).toString()));
        QCOMPARE(Media::probe(finished.first().at(1).toString()).display(), QSize(240, 160));

        // Annulation : aucun fichier laissé.
        finished.clear();
        QCOMPARE(exporter.exportEdit(a, {{"rotation", 90}}), QString());
        exporter.cancel();
        QVERIFY(finished.wait(30000));
        QVERIFY(!finished.first().at(0).toBool());
        QVERIFY(QDir(dir.path()).entryList({"*.part", "a (modifiée 2).mp4"}).isEmpty());
        QCOMPARE(exporter.exportEdit(a, {}), QString("Aucune modification à enregistrer."));
    }
};

QTEST_GUILESS_MAIN(EigaTest)
#include "eiga-test.moc"
