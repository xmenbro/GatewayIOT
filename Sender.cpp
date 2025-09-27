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
  if (!WiFiTCPClient.connect(ip, tcpPort)) 
  {
    Serial.println("Ошибка подключения к TCP серверу");
    WiFiTCPClient.stop();
    return false;
  }
  
  // Устанавливаем таймаут для операций
  WiFiTCPClient.setTimeout(5000);
  
  // Отправляем данные
  Serial.println("Данные для отправки: " + message);
  size_t bytesWritten = WiFiTCPClient.print(message);
  
  // Ждем отправки всех данных
  WiFiTCPClient.flush();
  
  // Проверяем успешность отправки
  bool success = (bytesWritten == message.length());
  
  // Закрываем соединение
  WiFiTCPClient.stop();
  delay(delayTime);
  
  return success;
}

// метод отправки по wifi udp с подтверждением ack
bool Sender::WiFiUDPSendWithAck(String message, byte* ip, const int udpPort, uint8_t delayTime)
{
  WiFiUDPClient.begin(udpPort);
  
  // Генерируем уникальный ID для пакета
  static uint16_t packetId = 0;
  packetId++;
  String messageWithId = String(packetId) + ":" + message;
  
  // Отправка данных
  WiFiUDPClient.beginPacket(ip, udpPort);
  size_t bytesWritten = WiFiUDPClient.print(messageWithId);
  bool packetSent = WiFiUDPClient.endPacket();
  
  if (!packetSent) 
  {
    Serial.println("Ошибка: не удалось отправить UDP пакет");
    WiFiUDPClient.stop();
    return false;
  }
  
  Serial.println("UDP пакет отправлен в буфер. Ожидание подтверждения...");
  Serial.println("ID пакета: " + String(packetId) + ", данные: " + message);
  
  // Ожидаем подтверждение от сервера
  unsigned long startTime = millis();
  while (millis() - startTime < 3000) 
  {
    int packetSize = WiFiUDPClient.parsePacket();
    if (packetSize > 0) 
    {
      String response = WiFiUDPClient.readString();
      response.trim();
      
      Serial.println("Получен ответ: " + response);
      
      // Проверяем, содержит ли ответ ID нашего пакета
      if (response.indexOf("ACK:" + String(packetId)) != -1) 
      {
        Serial.println("Подтверждение получено от сервера");
        WiFiUDPClient.stop();
        return true;
      }
    }
    delay(100);
  }
  
  Serial.println("Таймаут: подтверждение от сервера не получено");
  WiFiUDPClient.stop();
  return false;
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
