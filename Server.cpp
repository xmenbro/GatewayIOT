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

// метод для загрузки данных из конфига
void Server::LoadConfig() 
{
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(0, config);
  EEPROM.end();
  
  if (!config.configured) 
  {
    memset(&config, 0, sizeof(config));
    
    strncpy(config.ap_ssid, DEFAULT_AP_SSID, sizeof(config.ap_ssid) - 1);
    config.ap_ssid[sizeof(config.ap_ssid) - 1] = '\0';
    
    strncpy(config.ap_password, DEFAULT_AP_PASSWORD, sizeof(config.ap_password) - 1);
    config.ap_password[sizeof(config.ap_password) - 1] = '\0';
    
    config.ap_encryption = WIFI_AUTH_WPA_WPA2_PSK;
    
    strncpy(config.client_ssid, "-", sizeof(config.client_ssid) - 1);
    config.client_ssid[sizeof(config.client_ssid) - 1] = '\0';
    
    strncpy(config.client_password, "-", sizeof(config.client_password) - 1);
    config.client_password[sizeof(config.client_password) - 1] = '\0';
    
    config.use_wifi = true;
    config.use_ethernet = false;

    config.use_dhcp = true;

    strncpy(config.device_ip, "-", sizeof(config.device_ip) - 1);
    config.device_ip[sizeof(config.device_ip) - 1] = '\0';

    config.use_udp = false;
    config.use_tcp = true;
  
    strncpy(config.server_ip, "-", sizeof(config.server_ip) - 1);
    config.server_ip[sizeof(config.server_ip) - 1] = '\0';
    config.server_port = 0;//23.09.25

    config.delay = 5;//переодичность отправки данных(СЕК)
    config.input_method = true;//По умолчанию метод ввода датчик
    
    config.configured = true;
    saveConfig();
  }
  
  Serial.println("Конфигурация загружена из EEPROM");
}