#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QHostAddress>
#include <QMessageBox>
#include <QJsonValue>
#include <QJsonArray>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_loggingOut(false)
{
    ui->setupUi(this);
    ui->stackedWidget->setCurrentWidget(ui->loginPage);

    m_chatClient = new ChatClient(this);

    connect(m_chatClient, &ChatClient::connected, this, &MainWindow::connectedToServer);
    connect(m_chatClient, &ChatClient::disconnected, this, &MainWindow::disconnectedFromServer);
    connect(m_chatClient, &ChatClient::jsonReceived, this, &MainWindow::jsonReceived);
    connect(m_chatClient, &ChatClient::errorOccurred, this, &MainWindow::onErrorOccurred);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_loginButton_clicked()
{
    if (ui->serverEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请填写服务器地址"));
        return;
    }
    if (ui->usernameEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("提示"), QStringLiteral("请填写聊天昵称"));
        return;
    }

    m_loggingOut = false;
    m_chatClient->connectToServer(QHostAddress(ui->serverEdit->text().trimmed()), 1967);
}

void MainWindow::on_sayButton_clicked()
{
    if (!ui->sayLineEdit->text().trimmed().isEmpty()) {
        m_chatClient->sendMessage(ui->sayLineEdit->text().trimmed());
        ui->sayLineEdit->clear();
    }
}

void MainWindow::on_logoutButton_clicked()
{
    m_loggingOut = true;
    m_chatClient->disconnectFromHost();
    ui->stackedWidget->setCurrentWidget(ui->loginPage);
    ui->userListWidget->clear();
    ui->roomTextEdit->clear();
    ui->currentUserLabel->setText(QStringLiteral("当前用户：-"));
}

void MainWindow::connectedToServer()
{
    const QString userName = ui->usernameEdit->text().trimmed();
    ui->currentUserLabel->setText(QStringLiteral("当前用户：%1").arg(userName));
    ui->stackedWidget->setCurrentWidget(ui->chatPage);
    m_chatClient->sendMessage(userName, "login");
}

void MainWindow::disconnectedFromServer()
{
    if (m_loggingOut) {
        m_loggingOut = false;
        return;
    }
    if (ui->stackedWidget->currentWidget() == ui->chatPage) {
        QMessageBox::information(this, QStringLiteral("提示"),
                                 QStringLiteral("与服务器的连接已断开"));
        ui->stackedWidget->setCurrentWidget(ui->loginPage);
        ui->userListWidget->clear();
    }
}

void MainWindow::onErrorOccurred(const QString &errorString)
{
    if (m_loggingOut)
        return;

    // 连接阶段失败时给出提示；已连接后出现的错误交给 disconnectedFromServer 处理
    if (!m_chatClient->isConnected()) {
        QMessageBox::warning(this, QStringLiteral("错误"),
                             QStringLiteral("无法连接服务器：%1").arg(errorString));
        ui->stackedWidget->setCurrentWidget(ui->loginPage);
    }
}

void MainWindow::messageReceived(const QString &sender, const QString &text)
{
    ui->roomTextEdit->append(QString("%1 : %2").arg(sender, text));
}

void MainWindow::jsonReceived(const QJsonObject &docObj)
{
    const QJsonValue typeVal = docObj.value("type");
    if (typeVal.isNull() || !typeVal.isString())
        return;

    if (typeVal.toString().compare("message", Qt::CaseInsensitive) == 0) {
        const QJsonValue textVal = docObj.value("text");
        if (textVal.isNull() || !textVal.isString())
            return;
        const QString text = textVal.toString().trimmed();
        if (text.isEmpty())
            return;

        const QJsonValue senderVal = docObj.value("sender");
        if (senderVal.isNull() || !senderVal.isString())
            return;

        messageReceived(senderVal.toString(), textVal.toString());
    } else if (typeVal.toString().compare("newuser", Qt::CaseInsensitive) == 0) {
        const QJsonValue usernameVal = docObj.value("username");
        if (usernameVal.isNull() || !usernameVal.isString())
            return;

        userJoined(usernameVal.toString());
    } else if (typeVal.toString().compare("userdisconnected", Qt::CaseInsensitive) == 0) {
        const QJsonValue usernameVal = docObj.value("username");
        if (usernameVal.isNull() || !usernameVal.isString())
            return;

        userLeft(usernameVal.toString());
    } else if (typeVal.toString().compare("userlist", Qt::CaseInsensitive) == 0) {
        const QJsonValue userlistVal = docObj.value("userlist");
        if (userlistVal.isNull() || !userlistVal.isArray())
            return;

        userListReceived(userlistVal.toVariant().toStringList());
    } else if (typeVal.toString().compare("loginerror", Qt::CaseInsensitive) == 0) {
        // 服务器拒绝登录（如昵称已被占用）：断开连接并退回登录页
        const QString errorText = docObj.value("text").toString();
        m_loggingOut = true;
        m_chatClient->disconnectFromHost();
        ui->stackedWidget->setCurrentWidget(ui->loginPage);
        ui->userListWidget->clear();
        ui->roomTextEdit->clear();
        ui->currentUserLabel->setText(QStringLiteral("当前用户：-"));
        QMessageBox::warning(this, QStringLiteral("登录失败"),
                             errorText.isEmpty() ? QStringLiteral("该昵称已被占用") : errorText);
    }
}

void MainWindow::userJoined(const QString &user)
{
    ui->userListWidget->addItem(user);
}

void MainWindow::userLeft(const QString &user)
{
    const QList<QListWidgetItem *> items =
            ui->userListWidget->findItems(user, Qt::MatchExactly);
    for (QListWidgetItem *item : items) {
        delete ui->userListWidget->takeItem(ui->userListWidget->row(item));
    }
}

void MainWindow::userListReceived(const QStringList &list)
{
    ui->userListWidget->clear();
    ui->userListWidget->addItems(list);
}
