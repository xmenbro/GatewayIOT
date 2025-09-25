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

// метод для вывода данных из конфига
void Server::PrintConfig() 
{
  Serial.println("=== Текущая конфигурация ===");
  Serial.println("AP SSID: " + String(config.ap_ssid));
  Serial.println("AP Password: " + String(config.ap_password));
  Serial.println("AP Encryption: " + String(config.ap_encryption));
  Serial.println("Client SSID: " + String(config.client_ssid));
  Serial.println("Client Password: " + String(config.client_password));
  Serial.println("Use WiFi: " + String(config.use_wifi ? "Yes" : "No"));
  Serial.println("Use TCP: " + String(config.use_tcp ? "Yes" : "No"));
  Serial.println("Use Ethernet: " + String(config.use_ethernet ? "Yes" : "No"));
  Serial.println("Use DHCP: " + String(config.use_dhcp ? "Yes" : "No"));
  Serial.println("Device IP: " + String(config.device_ip));
  Serial.println("Use UDP: " + String(config.use_udp ? "Yes" : "No"));
  Serial.println("Server IP: " + String(config.server_ip));
  Serial.println("Server Port:" + String(config.server_port));
  Serial.println("Delay:" + String(config.delay));
  Serial.println("Use Pulsar: " + String(config.input_method ? "Yes" : "No"));
  Serial.println("============================");
}

// метод валидации айпи
bool Server::IsValidIP(const String ip) 
{
  int part1, part2, part3, part4;
  int dots = 0;
    char ap_ssid[32];

  // Проверяем количество точек
  for (int i = 0; i < ip.length(); i++) 
  {
    if (ip[i] == '.') 
      dots++;
    else if (ip[i] < '0' || ip[i] > '9') 
      return false; // Только цифры и точки
  }
  if (dots != 3) 
    return false; // Должно быть ровно 3 точки
  
  int parsed = sscanf(ip.c_str(), "%d.%d.%d.%d", &part1, &part2, &part3, &part4);
  if (parsed != 4) 
    return false; // Должно быть 4 части
  
  // Проверяем диапазоны значений
  if (part1 < 0 || part1 > 255) 
    return false;
  if (part2 < 0 || part2 > 255) 
    return false;
  if (part3 < 0 || part3 > 255) 
    return false;
  if (part4 < 0 || part4 > 255) 
    return false;
  
  return true;
}