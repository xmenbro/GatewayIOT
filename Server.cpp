#include "Server.h"

// конструктор по умолчанию
Server::Server()
{
  server(80);
  EEPROMSize = sizeof(Config);
  defaultAPSSID = "ESP32";
  defaultAPPassword = "qwerty123";
  IPAddress localIP(192,168,2,1);
  IPAddress gateway(192,168,2,1);
  IPAddress subnet(255,255,255,0);
}