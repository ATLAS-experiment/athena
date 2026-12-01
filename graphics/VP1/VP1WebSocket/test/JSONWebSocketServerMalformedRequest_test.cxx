/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "VP1WebSocket/JSONWebSocketServer.h"

#include <QCoreApplication>
#include <QEventLoop>
#include <QStringList>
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
  QStringList errors;
  QObject::connect(&client, &QWebSocket::connected, [&client]() {
    client.sendTextMessage(QStringLiteral("not JSON"));
    client.sendTextMessage(QStringLiteral(R"({"type":"unknown"})"));
    client.sendTextMessage(QStringLiteral(
        R"({"type":"setSystemEnabled","channel":"3DCocktail","system":"Hits","enabled":"yes"})"));
    client.sendTextMessage(QStringLiteral(
        R"({"type":"getObjectDetails","runNumber":"450000"})"));
  });
  QObject::connect(&server, &JSONWebSocketServer::malformedRequest,
                   [&loop, &errors](const QString& reason) {
                     errors.append(reason);
                     if (errors.size() == 4)
                       loop.quit();
                   });

  QTimer::singleShot(5000, &loop, &QEventLoop::quit);
  client.open(QUrl(QStringLiteral("ws://127.0.0.1:%1")
                       .arg(server.serverPort())));
  loop.exec();

  const bool valid =
      errors.size() == 4 &&
      errors.contains(QStringLiteral("Request is not a JSON object")) &&
      errors.contains(QStringLiteral("Unsupported request type")) &&
      errors.contains(
          QStringLiteral("Channel and system must be non-empty strings and enabled a boolean")) &&
      errors.contains(QStringLiteral(
          "Request identity fields must be non-empty strings"));
  return valid ? 0 : 1;
}
