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
  byte mac[6]; // физический адрес модуля
  EthernetClient EthTCPClient; // клиент eth tcp
  EthernetUDP EthUDPClient; // клиент eth udp
  WiFiClient WiFiTCPClient; // клиент wifi tcp
  WiFiUDP WiFiUDPClient; // клиент wifi udp
public:
//методы
  Sender(); // конструктор
  // метод отправки по eth udp
  bool EthUDPSend(const char* message, byte* ip, const int udpPort);
  // метод отправки по eth tcp
  bool EthTCPSend(const char* message, byte* ip, const int tcpPort);
  // метод отправки по wifi tcp
  bool WiFiTCPSend(String message, byte* ip, const int tcpPort);
  // метод отправки по wifi udp
  bool WiFiUDPSend(String message, byte* ip, const int udpPort);
  // метод ICMP пинга
  bool IcmpPingSend(byte* ip, const int timeout = 1000);
  // метод подключения к wifi как клиент 
  void ConnectWifi(char* ssid, char* password, bool dhcp, byte* ip);
  // метод подключения к eth
  void ConnectEth(bool dhcp, byte* ip);
  // метод проверки подключения по eth
  bool IsEthConnected();
};