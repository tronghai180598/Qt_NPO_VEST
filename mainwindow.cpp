#include "mainwindow.h"
#include "ui_mainwindow.h"

#include "mnemo/MnemoView.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include <QUrl>
#include <QNetworkRequest>
#include <QTableWidgetItem>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QPixmap>
#include <QBrush>

/*JSON Config → MnemoConfig (parse)
                ↓
         MnemoView::buildScenes()
                ↓
    ┌───────────┴───────────┐
    ↓                       ↓
MnemoImageStore      MnemoTagStore
(load & cache ảnh)   (map name→ID)
    ↓                       ↓
    └───────────┬───────────┘
                ↓
         Tạo các Item:
    - MnemoImageItem (static)
    - MnemoGetItem (dynamic)
    - MnemoSetItem (button)
    - MnemoInTabItem (navigation)
                ↓
         Thêm vào MnemoScene
                ↓
    paintEvent() → Scene::draw()
                ↓
         Mỗi Item::draw() */

/*1. mousePressEvent() 
   → toLogical() (chuyển tọa độ)
   
2. MnemoScene::mousePress()
   → Duyệt items ngược, tìm clickable
   → MnemoSetItem::onMousePress()
   → Trả về MnemoAction(SetTag, tagId=5, value=1)
   
3. MnemoView xử lý action
   → m_tagStore.setLocal(5, 1) (cập nhật local)
   → emit setRequested("MainPortRTU1.Unit1.Power", 1, "ON")
   
4. MainWindow::sendSetByTagName()
   → Tìm TagID từ m_tagIds["MainPortRTU1.Unit1.Power"]
   → POST /set{tagId} với {"value": 1}
   
5. Server trả về → updateTagTableFromJson()
   → m_tagValues["MainPortRTU1.Unit1.Power"] = 1
   → m_mnemoView->setTagValues(m_tagValues)
   
6. MnemoView::setTagValues()
   → m_tagStore.setByNameMap()
   → update() → paintEvent()
   
7. MnemoGetItem::draw()
   → tags->valueOrDefault(tagId) = 1
   → So sánh: 1 == 1 → vẽ btOn.png */

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_net(new QNetworkAccessManager(this))
{
    ui->setupUi(this);

    // Window chrome (min/max/close)
    setWindowFlags(Qt::Window
                   | Qt::WindowMinimizeButtonHint
                   | Qt::WindowMaximizeButtonHint
                   | Qt::WindowCloseButtonHint);

    // HTTP finished
    connect(m_net, &QNetworkAccessManager::finished,
            this, &MainWindow::onNetworkFinished);


    if (!tryEnableMnemo()) {
        showCenterMessage("Mnemo disabled: missing or invalid confdisp/config_tags.json.\n"
                          "Please copy confdisp/ next to the executable.");
    }
    logMessage("UI ready.");
}

MainWindow::~MainWindow()
{
    delete ui;
}
//--------------------------------------------------
// Helper: show message in center panel
//--------------------------------------------------
void MainWindow::showCenterMessage(const QString& msg)
{
    if (!ui->stackCenter) {
        logMessage("ERROR: stackCenter not found in UI.");
        return;
    }

    // Clear stack
    while (ui->stackCenter->count() > 0) {
        QWidget *w = ui->stackCenter->widget(0);
        ui->stackCenter->removeWidget(w);
        w->deleteLater();
    }

    auto *label = new QLabel(msg, ui->stackCenter);
    label->setWordWrap(true);
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("QLabel{font-size:14px; padding:16px; color:#b00020;}");
    
    ui->stackCenter->addWidget(label);
    ui->stackCenter->setCurrentWidget(label);

}

//--------------------------------------------------
// Helper: log
//--------------------------------------------------
void MainWindow::logMessage(const QString &msg)
{
    if (ui->plainTextLog) {
        ui->plainTextLog->appendPlainText(msg);
    }
}

//--------------------------------------------------
// Update table Name | Alarm | Status from /all
//--------------------------------------------------
void MainWindow::updateTagTableFromJson(const QByteArray &data)
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isArray()) {
        logMessage(QString("JSON parse error for /all: %1").arg(err.errorString()));
        return;
    }
    QJsonArray arr = doc.array();
    const int n = arr.size();

    // Cache tag values for mnemo rendering (cmd=get) + TagID for POST /set{tagID}
    m_tagValues.clear();
    m_tagIds.clear();


    if (!ui->tableDevices) return;

    if (ui->tableDevices->columnCount() < 3) {
        ui->tableDevices->setColumnCount(3);
    }

    ui->tableDevices->setHorizontalHeaderLabels(QStringList() << "Name" << "Alarm" << "Status");
    ui->tableDevices->clearContents();
    ui->tableDevices->setRowCount(n);

    // Lấy baseDir để load ảnh (tương tự như trong MnemoView)
    const QString appDir = QCoreApplication::applicationDirPath();
    const QString confDir = QDir(appDir).filePath("confdisp");

    for (int i = 0; i < n; ++i) {
        QJsonObject obj = arr.at(i).toObject();
        const QString tagName = obj.value("TagName").toString();
        const int value       = obj.value("Value").toInt();
        const int tagId       = obj.value("TagID").toInt();
        const QString status  = obj.value("Status").toString();

        m_tagValues.insert(tagName, value);
        m_tagIds.insert(tagName, tagId);
        m_tagStatus.insert(tagName, status);  // Lưu status

        auto *nameItem = new QTableWidgetItem(tagName);
        nameItem->setData(Qt::UserRole, tagId);

        const QString alarmText = (value != 0) ? "ON" : "OFF";
        auto *alarmItem = new QTableWidgetItem(alarmText);

        // Cập nhật màu cho alarm dựa trên value và status
        QString imageFile;
        QPixmap pm;
        
        if (status.contains("Авария", Qt::CaseInsensitive) || value == 2) {
            // Màu đỏ khi có tai họa
            imageFile = "bnred.png";
            pm = QPixmap(QDir(confDir).filePath(imageFile));
        } else if (value != 0) {
            // Màu xanh khi ON: thử lOnn.png trước, nếu không có thì dùng lOn.png
            imageFile = "lOnn.png";
            pm = QPixmap(QDir(confDir).filePath(imageFile));
            if (pm.isNull()) {
                imageFile = "lOn.png";
                pm = QPixmap(QDir(confDir).filePath(imageFile));
            }
        } else {
            // Màu xám khi OFF
            imageFile = "lOff.png";
            pm = QPixmap(QDir(confDir).filePath(imageFile));
        }
        
        // Set background nếu ảnh load được
        if (!pm.isNull()) {
            // Scale ảnh để fill cell
            const QPixmap scaledPm = pm.scaled(200, 60, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            alarmItem->setBackground(QBrush(scaledPm));
        }

        auto *statusItem = new QTableWidgetItem(status);

        ui->tableDevices->setItem(i, 0, nameItem);
        ui->tableDevices->setItem(i, 1, alarmItem);
        ui->tableDevices->setItem(i, 2, statusItem);
    }

    ui->tableDevices->resizeColumnsToContents();

    // Push values to mnemo view (for cmd=get rendering)
    if (m_useMnemo && m_mnemoView) {
        m_mnemoView->setTagValues(m_tagValues);
        m_mnemoView->setTagStatus(m_tagStatus);
    }
}
//--------------------------------------------------
// Enable config-driven Mnemo in center panel
//--------------------------------------------------
bool MainWindow::tryEnableMnemo()
{
    if (!ui->stackCenter) {
        logMessage("ERROR: stackCenter not found in UI.");
        return false;
    }

    const QString appDir  = QCoreApplication::applicationDirPath();
    const QString confDir = QDir(appDir).filePath("confdisp");
    const QString cfgPath = QDir(confDir).filePath("config_tags.json");

    if (!QFileInfo::exists(cfgPath)) {
        logMessage(QString("Mnemo config not found: %1").arg(cfgPath));
        return false;
    }

    auto *view = new MnemoView(ui->stackCenter);
    QString err;
    if (!view->load(cfgPath, confDir, &err)) {
        logMessage(QString("Mnemo load failed: %1").arg(err));
        view->deleteLater();
        return false;
    }

    // Replace center with mnemo view (single page)
    while (ui->stackCenter->count() > 0) {
        QWidget *w = ui->stackCenter->widget(0);
        ui->stackCenter->removeWidget(w);
        w->deleteLater();
    }
    ui->stackCenter->addWidget(view);
    ui->stackCenter->setCurrentWidget(view);

    m_useMnemo = true;
    m_mnemoView = view;

    connect(view, &MnemoView::tabChanged, this, [this](int id){
        logMessage(QString("Mnemo tab -> %1").arg(id));
    });

    connect(view, &MnemoView::setRequested, this, [this](const QString& tagName, int value, const QString& comment){
        sendSetByTagName(tagName, value, comment);
    });


    // Push cached tags (if already loaded)
    if (!m_tagValues.isEmpty()) {
        view->setTagValues(m_tagValues);
    }

    logMessage(QString("Mnemo enabled from: %1").arg(cfgPath));
    return true;
}

void MainWindow::sendSetByTagName(const QString& tgName, int value, const QString& comment)
{
    if (tgName.isEmpty()) {
        logMessage("ERROR: SET requested but tgName is empty.");
        return;
    }

    // Ensure we know TagID. It comes from GET /all.
    if (!m_tagIds.contains(tgName)) {
        logMessage(QString("ERROR: Unknown TagName '%1'. Please press Refresh (/all) first or fix tgName in JSON.")
                   .arg(tgName));
        return;
    }

    const int tagId = m_tagIds.value(tgName);

    // POST /set{tagId} with body {"value": ...}
    QUrl url(m_baseUrl + "/set" + QString::number(tagId));
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json; charset=utf-8");

    QJsonObject obj;
    obj["value"] = value;

    const QByteArray body = QJsonDocument(obj).toJson(QJsonDocument::Compact);

    logMessage(QString("POST %1  (TagName=%2 TagID=%3 value=%4%5)")
               .arg(url.toString())
               .arg(tgName)
               .arg(tagId)
               .arg(value)
               .arg(comment.isEmpty() ? "" : QString(" rm=%1").arg(comment)));

    m_net->post(req, body);
}

//--------------------------------------------------
// Refresh button: GET /all
//--------------------------------------------------
void MainWindow::on_btnRefreshAll_clicked()
{
    QUrl url(m_baseUrl + "/all");
    QNetworkRequest req(url);

    logMessage(QString("GET %1").arg(url.toString()));
    m_net->get(req);
}

//--------------------------------------------------
// Clear log button
//--------------------------------------------------
void MainWindow::on_btnClearLog_clicked()
{
    if (ui->plainTextLog) {
        ui->plainTextLog->clear();
        ui->plainTextLog->appendPlainText("Log cleared.");
    }
}

//--------------------------------------------------
// HTTP reply handler
//--------------------------------------------------
void MainWindow::onNetworkFinished(QNetworkReply *reply)
{
    const QUrl url = reply->request().url();
    const QString path = url.path();
    const QByteArray data = reply->readAll();
    const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();

    if (reply->error() != QNetworkReply::NoError) {
        logMessage(QString("HTTP ERROR %1: %2 (%3)")
                   .arg(httpStatus)
                   .arg(reply->errorString())
                   .arg(url.toString()));
        reply->deleteLater();
        return;
    }

    logMessage(QString("HTTP %1 OK, status=%2").arg(url.toString()).arg(httpStatus));
    logMessage("Body: " + QString::fromUtf8(data));
    logMessage("----------");

    if (path == "/all") {
        updateTagTableFromJson(data);
    }

    reply->deleteLater();
}
