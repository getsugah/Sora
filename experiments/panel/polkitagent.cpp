// GLib avant Qt : « signals » est une macro de Qt et un nom de champ de GLib.
#include <gio/gdesktopappinfo.h>
#include "polkitagent.h"
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <polkitqt1-details.h>
#include <polkitqt1-subject.h>
#include <pwd.h>
#include <unistd.h>

using namespace PolkitQt1;

namespace {
// Nom affiché d'un compte : champ GECOS (« Prénom Nom,,, ») sinon identifiant.
QVariantMap account(uid_t uid) {
    const passwd *pw = getpwuid(uid);
    const QString login = pw ? QString::fromLocal8Bit(pw->pw_name) : QString::number(uid);
    QString name = pw ? QString::fromLocal8Bit(pw->pw_gecos).section(',', 0, 0).trimmed() : QString();
    if (name.isEmpty()) name = login.left(1).toUpper() + login.mid(1);
    return {{"uid", int(uid)}, {"login", login}, {"name", name}};
}

QStringList commandOf(qint64 pid) {
    QFile f(QStringLiteral("/proc/%1/cmdline").arg(pid));
    if (!f.open(QIODevice::ReadOnly)) return {};
    QStringList args;
    for (const QByteArray &part : f.readAll().split('\0'))
        if (!part.isEmpty()) args << QString::fromLocal8Bit(part);
    return args;
}

// Nom lisible d'un processus : programme de sa ligne de commande, sinon /proc/PID/comm.
QString programOf(qint64 pid) {
    const QStringList args = commandOf(pid);
    if (!args.isEmpty()) return args.first().section('/', -1);
    QFile f(QStringLiteral("/proc/%1/comm").arg(pid));
    return f.open(QIODevice::ReadOnly) ? QString::fromLocal8Bit(f.readAll()).trimmed() : QString();
}

qint64 parentOf(qint64 pid) {
    QFile f(QStringLiteral("/proc/%1/stat").arg(pid));
    if (!f.open(QIODevice::ReadOnly)) return 0;
    const QByteArray s = f.readAll();
    const int close = s.lastIndexOf(')');
    return close < 0 ? 0 : s.mid(close + 2).split(' ').value(1).toLongLong();
}

// Fiche d'application d'un programme : scope systemd des applications lancées par le shell
// (app-sora-ID-PID.scope), sinon exécutable de la fiche.
GDesktopAppInfo *entryFor(qint64 pid) {
    QFile cg(QStringLiteral("/proc/%1/cgroup").arg(pid));
    if (cg.open(QIODevice::ReadOnly)) {
        const QString unit = QString::fromUtf8(cg.readAll()).trimmed().section('/', -1);
        if (unit.startsWith("app-") && unit.endsWith(".scope")) {
            QString id = unit.mid(4).chopped(6);
            for (const char *prefix : {"sora-", "gnome-", "kde-", "flatpak-"})
                if (id.startsWith(prefix)) id = id.mid(int(strlen(prefix)));
            id = id.section('-', 0, -2).replace("\\x2d", "-");
            if (auto *info = g_desktop_app_info_new((id + ".desktop").toUtf8().constData())) return info;
        }
    }
    const QString exe = QFileInfo(QStringLiteral("/proc/%1/exe").arg(pid)).symLinkTarget();
    if (exe.isEmpty()) return nullptr;
    const QString base = QFileInfo(exe).fileName();
    GDesktopAppInfo *found = nullptr;
    GList *all = g_app_info_get_all();
    for (GList *l = all; l && !found; l = l->next) {
        auto *info = G_APP_INFO(l->data);
        const char *e = g_app_info_get_executable(info);
        if (e && g_app_info_should_show(info) && QFileInfo(QString::fromUtf8(e)).fileName() == base)
            found = G_DESKTOP_APP_INFO(g_object_ref(info));
    }
    g_list_free_full(all, g_object_unref);
    return found;
}
}

PolkitAgent::PolkitAgent(QObject *parent) : QObject(parent) {}
PolkitAgent::~PolkitAgent() { if (m_result) cancel(); }

bool PolkitAgent::start() {
    const QByteArray id = qgetenv("XDG_SESSION_ID");
    const UnixSessionSubject subject = id.isEmpty() ? UnixSessionSubject(qint64(getpid())) : UnixSessionSubject(QString::fromLatin1(id));
    if (m_listener) return true;
    auto listener = std::make_unique<PolkitListener>(this);
    // En cas d'échec, polkit-qt remet le handle à zéro : l'écouteur peut être détruit.
    if (!listener->registerListener(subject, QStringLiteral("/org/sora/PolicyKit1/AuthenticationAgent"))) {
        qWarning() << "Agent polkit : enregistrement refusé (un autre agent est-il actif ?)";
        return false;
    }
    m_listener = std::move(listener);
    return true;
}

void PolkitAgent::initiateAuthentication(const QString &actionId, const QString &message, const QString &,
                                         const Details &details, const QString &cookie,
                                         const Identity::List &identities, Agent::AsyncResult *result) {
    if (m_result) {   // une demande à la fois
        result->setError(QStringLiteral("Une autre demande d'autorisation est en cours."));
        result->setCompleted();
        return;
    }
    m_result = result;
    m_cookie = cookie;
    m_message = message;
    m_error.clear();
    m_busy = m_waiting = false;
    m_identities.clear();
    m_users.clear();
    m_user = 0;
    for (Identity identity : identities) {
        const UnixUserIdentity person = identity.toUnixUserIdentity();
        if (!person.isValid()) continue;
        if (person.uid() == getuid()) m_user = m_identities.size();
        m_identities << identity;
        m_users << account(person.uid());
    }
    m_appName.clear();
    m_appIcon.clear();
    qint64 pid = details.lookup(QStringLiteral("polkit.subject-pid")).toLongLong();
    if (!pid) pid = details.lookup(QStringLiteral("polkit.caller-pid")).toLongLong();
    if (pid) resolveRequester(pid);
    m_details.clear();
    // pkexec : la commande qui sera lancée en administrateur (le processus appelant est pkexec).
    const qint64 caller = details.lookup(QStringLiteral("polkit.caller-pid")).toLongLong();
    const QStringList args = caller ? commandOf(caller) : QStringList();
    if (args.size() > 1 && args.first().section('/', -1) == QLatin1String("pkexec")) {
        m_details << QVariant(QVariantList{QStringLiteral("Commande"), args.mid(1).join(' ')});
        // Message de pkexec non traduit dans Debian : phrase de Sora, programme seul.
        if (actionId == QLatin1String("org.freedesktop.policykit.exec")) {
            QString program;
            for (const QString &arg : args.mid(1))
                if (!arg.startsWith('-')) { program = arg.section('/', -1); break; }
            if (!program.isEmpty())
                m_message = QStringLiteral("Un mot de passe administrateur est nécessaire pour lancer « %1 ».").arg(program);
        }
    }
    if (pid) {
        const QString name = m_appName.isEmpty() ? programOf(pid) : m_appName;
        m_details << QVariant(QVariantList{QStringLiteral("Demandé par"),
                                           (name.isEmpty() ? QString() : name + " · ") + QStringLiteral("processus %1").arg(pid)});
    }
    m_details << QVariant(QVariantList{QStringLiteral("Action"), actionId});
    if (m_identities.isEmpty()) {   // aucun compte utilisable : refus immédiat
        m_result = nullptr;
        result->setError(QStringLiteral("Aucun compte ne peut autoriser cette action."));
        result->setCompleted();
        return;
    }
    emit changed();
    startSession();
}

void PolkitAgent::resolveRequester(qint64 pid) {
    // Le programme demandeur ou l'un de ses parents (terminal pour pkexec, par exemple).
    for (int depth = 0; pid > 1 && depth < 6; ++depth, pid = parentOf(pid)) {
        if (GDesktopAppInfo *info = entryFor(pid)) {
            m_appName = QString::fromUtf8(g_app_info_get_name(G_APP_INFO(info)));
            if (GIcon *icon = g_app_info_get_icon(G_APP_INFO(info))) {
                gchar *text = g_icon_to_string(icon);
                m_appIcon = QString::fromUtf8(text);
                g_free(text);
            }
            g_object_unref(info);
            return;
        }
    }
}

void PolkitAgent::startSession() {
    if (m_session) m_session->deleteLater();
    m_waiting = false;
    m_session = new Agent::Session(m_identities.value(m_user), m_cookie, m_result, this);
    connect(m_session, &Agent::Session::request, this, [this](const QString &, bool) {
        if (!m_pending.isNull()) {
            m_session->setResponse(m_pending);
            m_pending.fill(QChar(0));
            m_pending.clear();
        } else m_waiting = true;
    });
    connect(m_session, &Agent::Session::completed, this, [this](bool gained) {
        if (!m_result || m_closing) return;
        if (gained) return finish();
        // Refusé : nouvelle session pour un nouvel essai, la fenêtre reste ouverte.
        m_busy = false;
        m_error = QStringLiteral("Mot de passe incorrect. Réessayez.");
        emit changed();
        emit failed();
        startSession();
    });
    connect(m_session, &Agent::Session::showError, this, [this](const QString &text) {
        if (!text.isEmpty()) { m_error = text; emit changed(); }
    });
    m_session->initiate();
}

void PolkitAgent::respond(const QString &password) {
    if (!m_result || !m_session || m_busy) return;
    m_busy = true;
    m_error.clear();
    emit changed();
    if (m_waiting) {
        m_waiting = false;
        m_session->setResponse(password);
    } else m_pending = password;
}

void PolkitAgent::selectUser(int index) {
    if (!m_result || index < 0 || index >= m_identities.size() || index == m_user || m_busy) return;
    m_user = index;
    m_error.clear();
    emit changed();
    startSession();
}

void PolkitAgent::cancel() {
    if (!m_result) return;
    m_closing = true;   // l'annulation peut signaler un échec tout de suite : pas de nouvel essai
    if (m_session) m_session->cancel();
    finish();
}

void PolkitAgent::cancelAuthentication() { cancel(); }

void PolkitAgent::finish() {
    Agent::AsyncResult *result = m_result;
    m_result = nullptr;
    if (m_session) { m_session->deleteLater(); m_session = nullptr; }
    m_pending.fill(QChar(0));
    m_pending.clear();
    m_busy = m_waiting = m_closing = false;
    m_error.clear();
    emit changed();
    if (result) result->setCompleted();
}
