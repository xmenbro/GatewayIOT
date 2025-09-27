#include "Sender.h"

// конструктор по умолчанию
Sender::Sender() : CS(10), mac{0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED} {}

// метод отправки по eth udp
void Sender::EthUDPSend(const char* message, byte* ip, const int udpPort, uint8_t delayTime)
{
  EthUDPClient.begin(udpPort);
  EthUDPClient.beginPacket(ip, udpPort);
  EthUDPClient.write(message);
  EthUDPClient.endPacket();
  delay(delayTime);
}

// метод отправки по eth tcp
void Sender::EthTCPSend(const char* message, byte* ip, const int tcpPort, uint8_t delayTime)
{
  if (EthTCPClient.connect(ip, tcpPort))
  {
    EthTCPClient.print(message);
    EthTCPClient.stop();
    delay(50);
  }
  else
  {
    Serial.println("Connection error");
    EthTCPClient.stop();
  }
  delay(delayTime);
}

// метод отправки по TCP через WiFi
bool Sender::WiFiTCPSend(String message, byte* ip, const int tcpPort, uint8_t delayTime)
{
  // if(WiFiTCPClient.connect(ip, tcpPort))
  // {
  //   WiFiTCPClient.print(message);
  //   WiFiTCPClient.stop();
  //   delay(50);
  // }
  // else
  // {
  //   Serial.println("Connection error");
  //   WiFiTCPClient.stop();
  // }
  // delay(delayTime);

  if (!WiFiTCPClient.connect(ip, tcpPort)) 
  {
    Serial.println("Ошибка подключения к TCP серверу");
    WiFiTCPClient.stop();
    return false;
  }
  
  // Устанавливаем таймаут для операций
  WiFiTCPClient.setTimeout(5000);
  
  // Отправляем данные
  size_t bytesWritten = WiFiTCPClient.print(message);
  
  // Ждем отправки всех данных
  WiFiTCPClient.flush();
  
  // Проверяем успешность отправки
  bool success = (bytesWritten == message.length());
  
  // if (success) 
  // {
  //   Serial.println("Данные успешно отправлены по TCP");
  //   Serial.println("Отправлено " + String(bytesWritten) + " байт");
  // } 
  // else 
  // {
  //   Serial.println("Ошибка отправки данных по TCP");
  //   Serial.println("Ожидалось: " + String(message.length()) + " байт, отправлено: " + String(bytesWritten) + " байт");
  // }
  
  // Закрываем соединение
  WiFiTCPClient.stop();
  delay(delayTime);
  
  return success;
}

// метод отправки по UDP через WiFi
void Sender::WiFiUDPSend(String message, byte* ip, const int udpPort, uint8_t delayTime)
{
  WiFiUDPClient.begin(udpPort);
  WiFiUDPClient.beginPacket(ip, udpPort);
  WiFiUDPClient.print(message);
  WiFiUDPClient.endPacket();
  delay(delayTime);
}

// метод подключения к wifi как клиент
void Sender::ConnectWifi(char* ssid, char* password, bool dhcp, byte* ip)
{
  // Попытка подключения к Wi-Fi
  if (strlen(ssid) > 0) 
  {
    if (!dhcp)
      WiFi.config(ip);

    WiFi.begin(ssid, password);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) 
    {
      delay(500);
      attempts++;
    }
  }
}

// метод подлючения к eth
void Sender::ConnectEth(bool dhcp, byte* ip)
{
  Ethernet.init(CS);

  if (dhcp)
  {
    if (Ethernet.begin(mac) == 0) 
      Serial.println("DHCP error! Check the connection.");
    else 
      Serial.println("Ethernet connected successfully!");
  }
  else
    Ethernet.begin(mac, ip);

  Serial.println(Ethernet.localIP());
}

// метод проверки подключения по eth
bool Sender::IsEthConnected()
{
  return Ethernet.hardwareStatus() != EthernetNoHardware && Ethernet.linkStatus() == LinkON;
}
