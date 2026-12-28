// onedrive-share-authfix (bigbob.fun): LD_PRELOAD library for nemo-transfer-engine.
// 1) The proprietary OneDrive plugin sends "Authorization: Bearer ..." to the uploadUrl of a Microsoft
//    upload session (pre-authenticated URL, tempauth parameter). Personal Microsoft accounts then answer
//    401 "unauthenticated". The header is removed in that case.
// 2) The plugin always uploads to drive/special/cameraroll (hard-coded). If the share page (patch
//    bigbob.fun-onedrive-share-folder) put an absolute path "/..." in userData.remoteDirName, the upload
//    session is created in drive/root:<path> instead.
// 3) Dropbox (proprietary plugin, fixed Pictures/ or Videos/ folder): if the same patch put a folder in
//    userData["bigbob.fun_remoteDir"], the path of the Dropbox-API-Arg header is rewritten.
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QStringList>
#include <QVariantMap>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <dlfcn.h>
#include <TransferEngine-qt5/mediaitem.h>
#include <TransferEngine-qt5/mediatransferinterface.h>

static QString g_remoteDir;   // remoteDirName of the last OneDrive transfer that read its MediaItem
static QString g_dropboxDir;  // userData["bigbob.fun_remoteDir"] of the last Dropbox transfer

static void *real(const char *sym, const char *ver)
{
    void *p = ver ? dlvsym(RTLD_NEXT, sym, ver) : nullptr;
    if (!p) p = dlsym(RTLD_NEXT, sym);
    return p;
}

MediaItem *MediaTransferInterface::mediaItem()
{
    typedef MediaItem *(*Fn)(MediaTransferInterface *);
    static Fn f = reinterpret_cast<Fn>(real("_ZN22MediaTransferInterface9mediaItemEv", nullptr));
    MediaItem *item = f(this);
    if (item) {
        const QString plugin = item->value(MediaItem::PluginId).toString();
        const QVariantMap ud = item->value(MediaItem::UserData).toMap();
        if (plugin == QLatin1String("OneDrive"))
            g_remoteDir = ud.value(QStringLiteral("remoteDirName")).toString();
        else if (plugin == QLatin1String("Dropbox"))
            g_dropboxDir = ud.value(QStringLiteral("bigbob.fun_remoteDir")).toString();
    }
    return item;
}

static bool isTempAuthUpload(const QUrl &u)
{
    const QString host = u.host().toLower();
    if (host == QLatin1String("graph.microsoft.com"))
        return false;
    const bool msHost = host.endsWith(QLatin1String(".microsoftpersonalcontent.com"))
            || host.endsWith(QLatin1String(".sharepoint.com"))
            || host.endsWith(QLatin1String(".live.com"))
            || host.endsWith(QLatin1String(".live.net"))
            || host.endsWith(QLatin1String(".1drv.com"));
    return msHost && u.query().contains(QLatin1String("tempauth="));
}

static QNetworkRequest fixed(const QNetworkRequest &r, const char *verb)
{
    QNetworkRequest c(r);
    const QUrl u = r.url();

    if (r.hasRawHeader("Authorization") && isTempAuthUpload(u)) {
        c.setRawHeader("Authorization", QByteArray()); // null value = header removed
        qWarning() << "bigbob.fun authfix:" << verb << "Authorization removed for" << u.host();
    }

    static const QString marker = QStringLiteral("/drive/special/cameraroll:/");
    QString s = u.toString(QUrl::FullyEncoded);
    if (qstrcmp(verb, "POST") == 0 && u.host().toLower() == QLatin1String("graph.microsoft.com")
            && s.contains(marker) && s.endsWith(QLatin1String(":/createUploadSession"))
            && g_remoteDir.startsWith(QLatin1Char('/'))) {
        QString enc;
        const QStringList parts = g_remoteDir.split(QLatin1Char('/'), QString::SkipEmptyParts);
        for (const QString &p : parts)
            enc += QLatin1Char('/') + QString::fromLatin1(QUrl::toPercentEncoding(p));
        s.replace(marker, QStringLiteral("/drive/root:") + enc + QLatin1Char('/'));
        c.setUrl(QUrl(s, QUrl::StrictMode));
        qWarning() << "bigbob.fun authfix: destination folder" << g_remoteDir;
        g_remoteDir.clear();
    }

    // Dropbox: the Dropbox-API-Arg header must stay ASCII (other characters as \\uXXXX)
    if (qstrcmp(verb, "POST") == 0 && u.host().toLower() == QLatin1String("content.dropboxapi.com")
            && u.path() == QLatin1String("/2/files/upload") && r.hasRawHeader("Dropbox-API-Arg")
            && g_dropboxDir.startsWith(QLatin1Char('/'))) {
        QJsonObject arg = QJsonDocument::fromJson(r.rawHeader("Dropbox-API-Arg")).object();
        const QString oldPath = arg.value(QStringLiteral("path")).toString();
        const QString name = oldPath.mid(oldPath.lastIndexOf(QLatin1Char('/')) + 1);
        if (!name.isEmpty()) {
            QString dir = g_dropboxDir;
            while (dir.endsWith(QLatin1Char('/')))
                dir.chop(1);
            arg.insert(QStringLiteral("path"), dir + QLatin1Char('/') + name);
            const QString json = QString::fromUtf8(QJsonDocument(arg).toJson(QJsonDocument::Compact));
            QByteArray ascii;
            for (const QChar ch : json) {
                if (ch.unicode() < 0x80)
                    ascii += char(ch.unicode());
                else
                    ascii += QStringLiteral("\\u%1").arg(ch.unicode(), 4, 16, QLatin1Char('0')).toLatin1();
            }
            c.setRawHeader("Dropbox-API-Arg", ascii);
            qWarning() << "bigbob.fun authfix: Dropbox, destination folder" << g_dropboxDir << "(instead of" << oldPath << ")";
        }
        g_dropboxDir.clear();
    }
    return c;
}

typedef QNetworkReply *(*RealFn)(QNetworkAccessManager *, const QNetworkRequest &, const QByteArray &);

QNetworkReply *QNetworkAccessManager::put(const QNetworkRequest &request, const QByteArray &data)
{
    static RealFn f = reinterpret_cast<RealFn>(real("_ZN21QNetworkAccessManager3putERK15QNetworkRequestRK10QByteArray", "Qt_5"));
    return f(this, fixed(request, "PUT"), data);
}

QNetworkReply *QNetworkAccessManager::post(const QNetworkRequest &request, const QByteArray &data)
{
    static RealFn f = reinterpret_cast<RealFn>(real("_ZN21QNetworkAccessManager4postERK15QNetworkRequestRK10QByteArray", "Qt_5"));
    return f(this, fixed(request, "POST"), data);
}
