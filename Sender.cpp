#include "Sender.h"

// конструктор по умолчанию
Sender::Sender()
{
  CS = 10;
  mac = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
}

// метод отправки по eth udp
void Sender::EthUDPSend(const char* message, byte* ip, const int udpPort, int delayTime)
{
  EthUDPClient.beginPacket(ip, udpPort);
  EthUDPClient.write(message);
  EthUDPClient.endPacket();
  delay(delayTime);
}