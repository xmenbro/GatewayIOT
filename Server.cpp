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

// метод для сохранения в конфиг
void Server::SaveConfig() 
{
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.put(0, config);
  EEPROM.commit();
  EEPROM.end();
  Serial.println("Конфигурация сохранена в EEPROM");
}