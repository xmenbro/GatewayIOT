#include <Arduino.h>
#include <SPI.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <Ethernet.h>
#include <EthernetUdp.h>

class Sender
{
private:
//поля
  int CS; // пин для подключения модуля eth
  byte mac[]; // физический адрес модуля
  EthernetClient EthTCPClient; // клиент eth tcp
  EthernetUDP EthUDPClient; // клиент eth udp
  WiFiClient WiFiTCPClient; // клиент wifi tcp
  WiFiUDP WiFiUDPClient; // клиент wifi udp
public:
//методы
  Sender(); // конструктор
  void EthUDPSend(); // метод отправки по eth udp
  void EthTCPSend(); // метод отправки по eth tcp
  void WifiTCPSend(); // метод отправки по wifi tcp
  void WifiUDPSend(); // метод отправки по wifi udp
  void Init(); // метод инициализации 
};