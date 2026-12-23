// Agent polkit de Sora : les demandes d'autorisation administrateur s'affichent dans le shell
// (PolkitDialog.qml), comme dans GNOME Shell. Le shell ne vérifie jamais le mot de passe :
// il le transmet à la session polkit-agent (programme d'aide setuid de polkit, PAM).
#pragma once
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <memory>
#include <polkitqt1-agent-listener.h>
#include <polkitqt1-agent-session.h>
#include <polkitqt1-identity.h>

class PolkitListener;

// État de la demande en cours, lu par PolkitDialog.qml. Existe même sans inscription (tests).
class PolkitAgent : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool open READ isOpen NOTIFY changed)
    Q_PROPERTY(QString message MEMBER m_message NOTIFY changed)
    Q_PROPERTY(QString appName MEMBER m_appName NOTIFY changed)
    Q_PROPERTY(QString appIcon MEMBER m_appIcon NOTIFY changed)
    Q_PROPERTY(QVariantList details MEMBER m_details NOTIFY changed)
    Q_PROPERTY(QVariantList users MEMBER m_users NOTIFY changed)
    Q_PROPERTY(int user READ user NOTIFY changed)
    Q_PROPERTY(QString error MEMBER m_error NOTIFY changed)
    Q_PROPERTY(bool busy MEMBER m_busy NOTIFY changed)

public:
    explicit PolkitAgent(QObject *parent = nullptr);
    ~PolkitAgent() override;
    // Enregistrement auprès de polkit pour la session de connexion du shell.
    bool start();
    bool isOpen() const { return m_result != nullptr; }
    int user() const { return m_user; }

    Q_INVOKABLE void respond(const QString &password);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void selectUser(int index);

    // Appelés par l'écouteur polkit.
    void initiateAuthentication(const QString &actionId, const QString &message, const QString &iconName,
                                const PolkitQt1::Details &details, const QString &cookie,
                                const PolkitQt1::Identity::List &identities,
                                PolkitQt1::Agent::AsyncResult *result);
    void cancelAuthentication();

signals:
    void changed();
    void failed();   // mot de passe refusé : la fenêtre secoue le champ

private:
    void startSession();
    void finish();
    void resolveRequester(qint64 pid);

    std::unique_ptr<PolkitListener> m_listener;
    PolkitQt1::Agent::AsyncResult *m_result = nullptr;
    QPointer<PolkitQt1::Agent::Session> m_session;
    PolkitQt1::Identity::List m_identities;
    QString m_cookie, m_message, m_appName, m_appIcon, m_error, m_pending;
    QVariantList m_details, m_users;
    int m_user = 0;
    bool m_busy = false, m_waiting = false, m_closing = false;
};

// Écouteur polkit, créé seulement pour s'inscrire. polkit-qt 0.200 laisse son handle
// d'inscription non initialisé et le désinscrit à la destruction : un écouteur jamais
// inscrit faisait geler ou planter la fermeture du shell (g_thread_join sur un déchet).
class PolkitListener : public PolkitQt1::Agent::Listener {
    Q_OBJECT
public:
    explicit PolkitListener(PolkitAgent *agent) : agent(agent) {}
public slots:
    void initiateAuthentication(const QString &actionId, const QString &message, const QString &iconName,
                                const PolkitQt1::Details &details, const QString &cookie,
                                const PolkitQt1::Identity::List &identities,
                                PolkitQt1::Agent::AsyncResult *result) override {
        agent->initiateAuthentication(actionId, message, iconName, details, cookie, identities, result);
    }
    bool initiateAuthenticationFinish() override { return true; }
    void cancelAuthentication() override { agent->cancelAuthentication(); }
private:
    PolkitAgent *agent;
};
