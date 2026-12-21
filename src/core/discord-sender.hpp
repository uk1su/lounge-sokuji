#pragma once
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QUrl>
#include <functional>
namespace quickscore {
QString discordChannelId(const QString &input);
QJsonObject discordMessage(const QString &scoreLine, const QString &nonce);
class DiscordSender final : public QObject {
public:
  using Completion = std::function<void(bool, QString)>;
  using LoungeCompletion = std::function<void(bool, QString, QJsonObject)>;
  explicit DiscordSender(QObject *parent = nullptr, QUrl testEndpoint = {});
  ~DiscordSender() override;
  bool busy() const { return !reply_.isNull(); }
  void cancel();
  void send(QString token, QString channel, QString content, Completion completion);
  void sendLounge(QUrl endpoint, QString ingestKey, const QJsonObject &payload,
                  Completion completion);
  void sendLounge(QUrl endpoint, QString ingestKey, const QJsonObject &payload,
                  LoungeCompletion completion);

private:
  void sendLoungeAttempt(QUrl url, QString ingestKey, QByteArray jsonBody, uint64_t serial,
                         int attempt, LoungeCompletion completion);
  QNetworkAccessManager manager_;
  QPointer<QNetworkReply> reply_;
  QUrl testEndpoint_;
  uint64_t serial_ = 0;
};
} // namespace quickscore
