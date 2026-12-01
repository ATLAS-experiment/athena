/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "VP1WebSocket/JSONWebSocketServer.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>

int main(int argc, char** argv)
{
  QCoreApplication application(argc, argv);
  JSONWebSocketServer server;
  if (!server.listen(0))
    return 1;

  QWebSocket client;
  QEventLoop loop;
  bool receivedHello = false;
  bool receivedEvent = false;
  QObject::connect(&server, &JSONWebSocketServer::clientConnected,
                   [&server]() {
                     server.sendMessage(
                         R"({"type":"eventData","eventNumber":"1234567890123456789"})");
                   });
  QObject::connect(
      &client, &QWebSocket::textMessageReceived,
      [&loop, &receivedHello, &receivedEvent](const QString& message) {
                     const QJsonObject object =
                         QJsonDocument::fromJson(message.toUtf8()).object();
                     const QString type =
                         object.value(QStringLiteral("type")).toString();
                     if (type == QStringLiteral("serverHello")) {
                       receivedHello =
                           object.value(QStringLiteral("protocol")).toString() ==
                               QStringLiteral("vp1-json") &&
                           object.value(
                               QStringLiteral("protocolVersion")).toInt() == 1 &&
                           object.value(QStringLiteral("capabilities")).isArray();
                     } else if (type == QStringLiteral("eventData")) {
                       receivedEvent = message.contains(
                           QStringLiteral("1234567890123456789"));
                     }
                     if (receivedHello && receivedEvent)
                       loop.quit();
      });

  QTimer::singleShot(5000, &loop, &QEventLoop::quit);
  client.open(QUrl(QStringLiteral("ws://127.0.0.1:%1")
                       .arg(server.serverPort())));
  loop.exec();
  return receivedHello && receivedEvent ? 0 : 1;
}
