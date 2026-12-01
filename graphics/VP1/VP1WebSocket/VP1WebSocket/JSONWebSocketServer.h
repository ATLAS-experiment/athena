/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef VP1WEBSOCKET_JSONWEBSOCKETSERVER_H
#define VP1WEBSOCKET_JSONWEBSOCKETSERVER_H

#include <QObject>
#include <QList>
#include <QString>

class QByteArray;
class QWebSocket;
class QWebSocketServer;

class JSONWebSocketServer : public QObject {
  Q_OBJECT

public:
  explicit JSONWebSocketServer(QObject* parent = nullptr);
  ~JSONWebSocketServer() override;

  /// Process-wide listener owned by QCoreApplication. The first call chooses
  /// the port; later callers attach to the existing transport.
  static JSONWebSocketServer* applicationInstance(
      quint16 port, QString* errorString = nullptr);

  bool listen(quint16 port);
  quint16 serverPort() const;
  QString errorString() const;

public Q_SLOTS:
  void sendMessage(const QByteArray& message);

Q_SIGNALS:
  void clientConnected();
  void systemEnabledRequested(const QString& channel,
                              const QString& system,
                              bool enabled);
  void prdCollectionEnabledRequested(const QString& collection, bool enabled);
  void detailRequested(const QString& runNumber,
                       const QString& eventNumber,
                       const QString& collection,
                       const QString& hitId);
  void malformedRequest(const QString& reason);

private Q_SLOTS:
  void acceptConnection();
  void processTextMessage(const QString& message);
  void removeClient();

private:
  QWebSocketServer* m_server = nullptr;
  QList<QWebSocket*> m_clients;
};

#endif
