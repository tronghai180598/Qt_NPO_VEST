#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QHash>
#include <QTimer>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MnemoView;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnRefreshAll_clicked();             // GET /all
    void on_btnClearLog_clicked();               // clear log
    void onNetworkFinished(QNetworkReply *reply);

private:
    Ui::MainWindow *ui;

    QNetworkAccessManager *m_net = nullptr;
    QTimer *m_refreshTimer = nullptr;  // Auto refresh timer
    QString m_baseUrl = "http://192.168.0.169:3000";  // IP:port server

    // ---- Mnemo (config-driven) ----
    bool m_useMnemo = false;
    MnemoView* m_mnemoView = nullptr;
    QHash<QString,int> m_tagValues; // TagName -> Value (from /all)
    QHash<QString,int> m_tagIds;    // TagName -> TagID (from /all)
    QHash<QString,QString> m_tagStatus; // TagName -> Status (from /all)
    void sendSetByTagName(const QString& tgName, int value, const QString& comment);

    bool tryEnableMnemo(); // Step-1: enable config-driven center if confdisp/config_tags.json is present
    void showCenterMessage(const QString& msg);

    // helpers
    void logMessage(const QString &msg);
    void updateTagTableFromJson(const QByteArray &data);
};

#endif // MAINWINDOW_H
