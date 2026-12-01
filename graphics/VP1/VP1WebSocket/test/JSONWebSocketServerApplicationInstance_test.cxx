/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "VP1WebSocket/JSONWebSocketServer.h"

#include <QCoreApplication>

int main(int argc, char** argv)
{
  QCoreApplication application(argc, argv);
  QString error;
  JSONWebSocketServer* first =
      JSONWebSocketServer::applicationInstance(0, &error);
  if (!first || !error.isEmpty() || first->serverPort() == 0)
    return 1;

  JSONWebSocketServer* second =
      JSONWebSocketServer::applicationInstance(0);
  return second == first &&
                 second->parent() == QCoreApplication::instance()
             ? 0
             : 1;
}
