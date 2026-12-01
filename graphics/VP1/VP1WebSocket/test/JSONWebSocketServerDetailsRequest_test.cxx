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
        R"({"type":"getObjectDetails","runNumber":"450000","eventNumber":"1234567890123456789","collection":"PixelClusters","id":"0x208845066000000"})"));
  });
  QObject::connect(
      &server, &JSONWebSocketServer::detailRequested,
      [&loop, &received](const QString& runNumber,
                         const QString& eventNumber,
                         const QString& collection,
                         const QString& hitId) {
        received = runNumber == QStringLiteral("450000") &&
                   eventNumber == QStringLiteral("1234567890123456789") &&
                   collection == QStringLiteral("PixelClusters") &&
                   hitId == QStringLiteral("0x208845066000000");
        loop.quit();
      });

  QTimer::singleShot(5000, &loop, &QEventLoop::quit);
  client.open(QUrl(QStringLiteral("ws://127.0.0.1:%1")
                       .arg(server.serverPort())));
  loop.exec();
  return received ? 0 : 1;
}
