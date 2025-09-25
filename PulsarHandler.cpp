#include "PulsarHandler.h"

// конструктор по умолчанию
PulsarHandler::PulsarHandler()
{
  pulsarUART(1);
  tx = 11;
  rx = 10;
  channelsCount = 6;
  paramsCount = 6;

  // Массив параметров с названиями
  deviceParams[paramsCount] = 
  {
    {
      {{(netAddress >> 24) & 0xFF, (netAddress >> 16) & 0xFF, (netAddress >> 8) & 0xFF, netAddress & 0xFF}, 
      0x0A, 0x0C, {0x06, 0x00}, {0x02, 0x00}},
      "Время работы с ошибками",
      "ч"
    },
    {
      {{(netAddress >> 24) & 0xFF, (netAddress >> 16) & 0xFF, (netAddress >> 8) & 0xFF, netAddress & 0xFF},
      0x0A, 0x0C, {0xB0, 0x00}, {0x01, 0x00}},
      "Напряжение батарейки",
      "мВ"
    },
    {
      {{(netAddress >> 24) & 0xFF, (netAddress >> 16) & 0xFF, (netAddress >> 8) & 0xFF, netAddress & 0xFF},
      0x01, 0x0E, {0x00, 0x00, 0x01, 0x00}, {0x01, 0x00}},
      "Время нормальной работы", 
      "ч"
    },
    {
      {{(netAddress >> 24) & 0xFF, (netAddress >> 16) & 0xFF, (netAddress >> 8) & 0xFF, netAddress & 0xFF},
      0x01, 0x0E, {0x00, 0x00, 0x02, 0x00}, {0x01, 0x00}},
      "Текущие ошибки",
      "шт"
    },
    {
      {{(netAddress >> 24) & 0xFF, (netAddress >> 16) & 0xFF, (netAddress >> 8) & 0xFF, netAddress & 0xFF},
      0x0A, 0x0C, {0x08, 0x00}, {0x01, 0x00}},
      "Время наработки",
      "ч"
    },
    //12 22 36 91 0A 0C 09 00 01 00 41 A9
    {
      {{(netAddress >> 24) & 0xFF, (netAddress >> 16) & 0xFF, (netAddress >> 8) & 0xFF, netAddress & 0xFF},
      0x0A, 0x0C, {0x09, 0x00}, {0x01, 0x00}},
      "Накопленные ошибки",
      "шт"
    }
  };
}