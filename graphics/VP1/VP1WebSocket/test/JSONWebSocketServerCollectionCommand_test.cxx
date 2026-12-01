/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "VP1WebSocket/JSONWebSocketServer.h"

#include <QCoreApplication>
#include <QEventLoop>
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
  bool received = false;
  QObject::connect(&client, &QWebSocket::connected, [&client]() {
    client.sendTextMessage(QStringLiteral(
        R"({"type":"setPRDCollectionEnabled","collection":"PixelClusters","enabled":true})"));
  });
  QObject::connect(
      &server, &JSONWebSocketServer::prdCollectionEnabledRequested,
      [&loop, &received](const QString& collection, bool enabled) {
        received = collection == QStringLiteral("PixelClusters") && enabled;
        loop.quit();
      });

  QTimer::singleShot(5000, &loop, &QEventLoop::quit);
  client.open(QUrl(QStringLiteral("ws://127.0.0.1:%1")
                       .arg(server.serverPort())));
  loop.exec();
  return received ? 0 : 1;
}
