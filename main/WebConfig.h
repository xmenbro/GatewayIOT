#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <EEPROM.h>
#include "Sender.h"
#include "PulsarHandler.h"

#define EEPROM_SIZE 512
#define DEFAULT_AP_SSID "ESP32"
#define DEFAULT_AP_PASSWORD "qwerty123"

class WebConfig 
{
private:
  // поля
  WebServer server;  // web server
  unsigned long previousSendTime;
  bool isSending;
  // Структура для хранения настроек
  struct Config 
  {
    uint32_t magic; // маркер для EEPROM
    //Настрйки точки доступа Wi-Fi
    char ap_ssid[32];      //Имя сети:
    char ap_password[64];  //пароль
    wifi_auth_mode_t ap_encryption;

    //настройки Wi-Fi клиента
    char client_ssid[32];
    char client_password[64];

    //настройки передачи данных
    bool use_wifi;
    bool use_ethernet;

    //Жека добавление настройки динамического ip и поле для порта
    bool use_dhcp;       //dhcp - true / static - false
    char device_ip[16];  //Ip адрес устройства
    char mask[16]; // маска сети
    char gateway[16]; // шлюз
    bool use_tcp;
    bool use_udp;
    char server_ip[16];
    uint16_t server_port;  //порт сервера

    uint8_t delay;  //переодичность отправки данных

    //Настройка источника данных
    bool input_method;  //способ ввода данных - датчик = true / вручную = false
    //String manualData;
    char manualData[128]; // поле ручного ввода
  };

  Config config;
  int EEPROMSize;                 // размер постоянной памяти
  const char* defaultAPSSID;      // SSID точки доступа по умолчанию
  const char* defaultAPPassword;  // пароль точки доступа по умолчанию
  String wifiOptions;             // список доступных сетей
  // включение классов
  Sender sender;
  PulsarHandler pulsarHandler;

  // методы
  void SaveConfig();                // метод для сохранения в конфиг
  void LoadConfig();                // метод для загрузки данных из конфига
  void PrintConfig();               // метод для вывода данных из конфига
  void HandleRoot();                // обработчик главной страницы
  void HandleAPSettings();          // обработчик настроек точки доступа
  void HandleClientSettings();      // обработчик настроек вайфай клиента
  void HandleDataSettings();        // обработчик настроек передачи данных
  void HandleDataSource();          // обработчик настроек источника данных
  bool IsValidIP(const String ip);  // метод валидации айпи
  byte* ConvertIPToByte(char* ip);  // метод конвертации ip в массив byte
  bool SendDataToServerWifi(String manualData, byte* serverIP); // метод периодичной отправки данных на сервер по wifi
  bool SendDataToServerEth(String manualData, byte* serverIP); // метод периодической отправки данных на сервер по eth

public:
  // Задачи
  void HandleServerTask(); // задача работы сервера
  void OperateDataTask(); // задача обработки данных
  // методы
  WebConfig();
  void Start();  // метод запуска сервера и инициализации
};