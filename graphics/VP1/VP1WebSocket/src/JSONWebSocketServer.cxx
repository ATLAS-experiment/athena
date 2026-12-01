/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "VP1WebSocket/JSONWebSocketServer.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QPointer>
#include <QtAlgorithms>

JSONWebSocketServer::JSONWebSocketServer(QObject* parent)
    : QObject(parent),
      m_server(new QWebSocketServer(
          QStringLiteral("VP1 JSON interface"),
          QWebSocketServer::NonSecureMode, this))
{
  connect(m_server, &QWebSocketServer::newConnection,
          this, &JSONWebSocketServer::acceptConnection);
}

JSONWebSocketServer::~JSONWebSocketServer()
{
  m_server->close();
  qDeleteAll(m_clients);
}

JSONWebSocketServer* JSONWebSocketServer::applicationInstance(
    quint16 port, QString* errorString)
{
  static QPointer<JSONWebSocketServer> server;
  if (server)
    return server;

  auto* candidate =
      new JSONWebSocketServer(QCoreApplication::instance());
  if (!candidate->listen(port)) {
    if (errorString)
      *errorString = candidate->errorString();
    delete candidate;
    return nullptr;
  }
  server = candidate;
  return server;
}

bool JSONWebSocketServer::listen(quint16 port)
{
  // Loopback-only is intentional. Remote use goes through an SSH tunnel.
  return m_server->listen(QHostAddress::LocalHost, port);
}

quint16 JSONWebSocketServer::serverPort() const
{
  return m_server->serverPort();
}

QString JSONWebSocketServer::errorString() const
{
  return m_server->errorString();
}

void JSONWebSocketServer::acceptConnection()
{
  while (m_server->hasPendingConnections()) {
    QWebSocket* client = m_server->nextPendingConnection();
    m_clients.append(client);
    connect(client, &QWebSocket::textMessageReceived,
            this, &JSONWebSocketServer::processTextMessage);
    connect(client, &QWebSocket::disconnected,
            this, &JSONWebSocketServer::removeClient);
    const QJsonObject hello{
        {QStringLiteral("type"), QStringLiteral("serverHello")},
        {QStringLiteral("protocol"), QStringLiteral("vp1-json")},
        {QStringLiteral("protocolVersion"), 1},
        {QStringLiteral("supportedProtocolVersions"), QJsonArray{1}},
        {QStringLiteral("capabilities"),
         QJsonArray{QStringLiteral("eventMetadata"),
                    QStringLiteral("systemDiscovery"),
                    QStringLiteral("systemControl"),
                    QStringLiteral("prdCollectionDiscovery"),
                    QStringLiteral("prdCollectionControl"),
                    QStringLiteral("eventData"),
                    QStringLiteral("objectDetails")}}};
    client->sendTextMessage(
        QString::fromUtf8(QJsonDocument(hello).toJson(QJsonDocument::Compact)));
    emit clientConnected();
  }
}

void JSONWebSocketServer::sendMessage(const QByteArray& message)
{
  const QString text = QString::fromUtf8(message);
  for (QWebSocket* client : m_clients)
    client->sendTextMessage(text);
}

void JSONWebSocketServer::processTextMessage(const QString& message)
{
  QJsonParseError parseError;
  const QJsonDocument document =
      QJsonDocument::fromJson(message.toUtf8(), &parseError);
  if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
    emit malformedRequest(QStringLiteral("Request is not a JSON object"));
    return;
  }

  const QJsonObject object = document.object();
  const QString type = object.value(QStringLiteral("type")).toString();
  if (type == QStringLiteral("setSystemEnabled")) {
    const QString channel =
        object.value(QStringLiteral("channel")).toString();
    const QString system = object.value(QStringLiteral("system")).toString();
    const QJsonValue enabled = object.value(QStringLiteral("enabled"));
    if (channel.isEmpty() || system.isEmpty() || !enabled.isBool()) {
      emit malformedRequest(QStringLiteral(
          "Channel and system must be non-empty strings and enabled a boolean"));
      return;
    }
    emit systemEnabledRequested(channel, system, enabled.toBool());
    return;
  }

  if (type == QStringLiteral("setPRDCollectionEnabled")) {
    const QString collection =
        object.value(QStringLiteral("collection")).toString();
    const QJsonValue enabled = object.value(QStringLiteral("enabled"));
    if (collection.isEmpty() || !enabled.isBool()) {
      emit malformedRequest(QStringLiteral(
          "Collection must be a non-empty string and enabled a boolean"));
      return;
    }
    emit prdCollectionEnabledRequested(collection, enabled.toBool());
    return;
  }

  if (type != QStringLiteral("getObjectDetails")) {
    emit malformedRequest(QStringLiteral("Unsupported request type"));
    return;
  }

  const QString runNumber = object.value(QStringLiteral("runNumber")).toString();
  const QString eventNumber = object.value(QStringLiteral("eventNumber")).toString();
  const QString collection = object.value(QStringLiteral("collection")).toString();
  const QString hitId = object.value(QStringLiteral("id")).toString();
  if (runNumber.isEmpty() || eventNumber.isEmpty() ||
      collection.isEmpty() || hitId.isEmpty()) {
    emit malformedRequest(
        QStringLiteral("Request identity fields must be non-empty strings"));
    return;
  }
  emit detailRequested(runNumber, eventNumber, collection, hitId);
}

void JSONWebSocketServer::removeClient()
{
  QWebSocket* client = qobject_cast<QWebSocket*>(sender());
  if (!client)
    return;
  m_clients.removeAll(client);
  client->deleteLater();
}
