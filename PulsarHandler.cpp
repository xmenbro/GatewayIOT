#include "PulsarHandler.h"

// конструктор по умолчанию
PulsarHandler::PulsarHandler(HardwareSerial& serial): pulsarUART(serial), tx(11), rx(10), channelsCount(6), paramsCount(6), netAddress(0)
{
  deviceParams = new DeviceParam[paramsCount];
  pulsarUART.begin(9600, SERIAL_8N1, rx, tx);
  delay(500);
  
  //netAddressStr = GetNetAddress();
  
  // инициализируем параметры после получения адреса
  InitDeviceParams();
  
  //Serial.print("Network Address (HEX): 0x");
  //Serial.println(netAddress, HEX);
}

// деструктор
PulsarHandler::~PulsarHandler()
{
  delete[] deviceParams;
}

// метод инициализации параметров устройства
void PulsarHandler::InitDeviceParams()
{
  DeviceParam params[paramsCount] = 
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
    {
      {{(netAddress >> 24) & 0xFF, (netAddress >> 16) & 0xFF, (netAddress >> 8) & 0xFF, netAddress & 0xFF},
      0x0A, 0x0C, {0x09, 0x00}, {0x01, 0x00}},
      "Накопленные ошибки",
      "шт"
    }
  };

  // копируем в динамический массив
  for(int i = 0; i < paramsCount; i++) 
  {
    deviceParams[i] = params[i];
  }
}

// метод сборки фрейма
size_t PulsarHandler::AssembleFrame(const Frame frame, uint8_t *buffer) 
{
    size_t position = 0;
    
    // Копируем адрес (4 байта)
    memcpy(buffer + position, frame.address, 4);
    position += 4;
    
    // Копируем функцию (1 байт)
    buffer[position++] = frame.fn;
    
    // Копируем длину (1 байт)
    buffer[position++] = frame.len;
    
    // Копируем полезные данные (length - 10 байт)
    size_t payloadLength = frame.len - 10;
    memcpy(buffer + position, frame.payload, payloadLength);
    position += payloadLength;
    
    // Копируем ID (2 байта)
    memcpy(buffer + position, frame.id, 2);
    position += 2;
    
    return position; // Возвращаем длину данных для CRC
}

// метод отправки данных
void PulsarHandler::SendUart(const Frame frame) 
{ 
    // Собираем все данные (кроме CRC) в буфер
    uint8_t buffer[255];
    size_t dataLength = AssembleFrame(frame, buffer);
    
    // Рассчитываем CRC для этого буфера
    uint16_t crcValue = crc16(buffer, dataLength);
    
    // Собираем полный фрейм для отправки (данные + CRC)
    uint8_t fullFrame[dataLength + 2];
    memcpy(fullFrame, buffer, dataLength);
    fullFrame[dataLength] = crcValue & 0xFF;    // Младший байт CRC
    fullFrame[dataLength + 1] = crcValue >> 8;  // Старший байт CRC

    Serial.println("\nSending:");
    pulsarUART.write(fullFrame, sizeof(fullFrame));
    
    for (size_t i = 0; i < sizeof(fullFrame); i++) 
    {
        Serial.print(fullFrame[i], HEX);
        Serial.print(" ");
    }
    Serial.println();
    
    pulsarUART.flush();
}

// метод получения данных от устройства
void PulsarHandler::GetData(uint8_t* buffer, size_t buffer_size) 
{
  size_t i = 0;
  while (pulsarUART.available() && i < buffer_size) 
  {
    buffer[i++] = pulsarUART.read();
  }
}

// метод для извлечения payload
uint64_t PulsarHandler::GetPayload(uint8_t* data, const size_t len) 
{
  uint64_t result = 0;

  for (int i = len - 5; i >= 6; i--) 
  {
    result = (result << 8) | data[i];
  }
  return result;
}

// Универсальный метод для получения и обработки данных
bool PulsarHandler::ReceiveAndProcessData(const Frame frame, std::function<void(uint8_t*, size_t)> handler)
{
  size_t dataLen = pulsarUART.available();
  uint8_t* buffer = new uint8_t[dataLen];
  bool success = false;
  
  GetData(buffer, dataLen);
  
  if (CheckData(buffer, dataLen, frame)) 
  {
    PrintData(buffer, dataLen);
    success = true;
    
    if (handler != nullptr) 
    {
      handler(buffer, dataLen);
    }
  }
  
  delete[] buffer;
  return success;
}

// Обработчик для извлечения сетевого адреса
String PulsarHandler::HandleNetAddress(uint8_t* buffer, size_t dataLen)
{
  netAddress = 0;
  String addr = "";
  for (int i = 0; i < 4 && i < dataLen; i++) 
  {
    netAddress = (netAddress << 8) | buffer[i];
    addr += String(buffer[i], HEX);
    if (i < 3) addr += ".";
  }
  return addr;
}

// Обработчик для получения значений каналов
String PulsarHandler::HandleChannels(uint8_t* buffer, size_t dataLen)
{
  float* channelValues = GetChannelsValues(buffer, dataLen);
  String channelsStr = "";
  
  Serial.println("\nChannel values:");
  channelsStr = "\nChannel values:\n";
  for (int i = 0; i < channelsCount; i++) 
  {
    Serial.print("Channel ");
    Serial.print(i + 1);
    Serial.print(": ");
    Serial.println(channelValues[i], 6);
    channelsStr += "Channel " + String(i + 1) + ": " + String(channelValues[i]) + "\n";
  }
  
  delete[] channelValues;
  return channelsStr;
}

// Обработчик для получения даты и времени
String PulsarHandler::HandleDateTime(uint8_t* buffer, size_t dataLen)
{
  String dateTimeStr = "";
  DateTime dateTime = GetCurrentDateTime(buffer, dataLen);
  dateTimeStr = PrintDateTime(dateTime);
  return dateTimeStr;
}

// метод для считывания значений каналов
float* PulsarHandler::GetChannelsValues(const uint8_t *data, size_t dataLength) 
{
    const uint8_t *payload = data + 6;
    size_t payloadLength = dataLength - 10;
    
    int bytesPerChannel = payloadLength / channelsCount;
    float *values = new float[channelsCount];
    
    for (int i = 0; i < channelsCount; i++) 
    {
        const uint8_t *channelData = payload + (i * bytesPerChannel);
        
        // Преобразуем 4 байта в float
        uint8_t floatBytes[4] = {channelData[0], channelData[1], channelData[2], channelData[3]};
        
        // заносим это в values
        memcpy(&values[i], floatBytes, 4);
    }
    
    return values;
}

// метод для получения даты и времени
PulsarHandler::DateTime PulsarHandler::GetCurrentDateTime(const uint8_t* data, size_t dataLen)
{
  DateTime dt;
  
  // Проверяем, что данных достаточно
  if (dataLen < 6 + 6) 
  {
    Serial.println("Недостаточно данных");
    return dt;
  }
  
  const uint8_t *payload = data + 6;
  
  dt.year = payload[0];
  dt.month = payload[1];
  dt.day = payload[2];
  dt.hour = payload[3];
  dt.minute = payload[4];
  dt.second = payload[5];
  
  return dt;
}

//метод вывода данных
void PulsarHandler::PrintData(uint8_t* data, size_t len) 
{
  Serial.println("\nReceived:");
  for (size_t i = 0; i < len; i++) 
  {
    Serial.print(data[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}

// метод вывода даты и времени
String PulsarHandler::PrintDateTime(const DateTime dateTime)
{
  String dateTimeStr = "";
  Serial.println("\nDate and Time:");
  Serial.print("Date: ");
  dateTimeStr = "\nDate and Time:\nDate: ";
  if (dateTime.day < 10)
  {
    Serial.print("0");
    dateTimeStr += "0";
  }
  Serial.print(dateTime.day);
  Serial.print(".");
  dateTimeStr += String(dateTime.day) + ".";
  if (dateTime.month < 10)
  {
    Serial.print("0");
    dateTimeStr += "0";
  }
  Serial.print(dateTime.month);
  Serial.print(".");
  Serial.println(2000 + dateTime.year);
  
  Serial.print("Time: ");
  dateTimeStr += String(dateTime.month) + "." + String(2000 + dateTime.year) + "\n" + "Time: ";
  if (dateTime.hour < 10)
  {
    Serial.print("0");
    dateTimeStr += "0";
  }
  Serial.print(dateTime.hour);
  Serial.print(":");
  dateTimeStr += String(dateTime.hour) + ":";
  if (dateTime.minute < 10)
  {
    Serial.print("0");
    dateTimeStr += "0";
  }
  Serial.print(dateTime.minute);
  Serial.print(":");
  dateTimeStr += String(dateTime.minute) + ":";
  if (dateTime.second < 10)
  {
    Serial.print("0");
    dateTimeStr += "0";
  } 
  Serial.println(dateTime.second);
  dateTimeStr += String(dateTime.second) + "\n";
  
  return dateTimeStr;
}

// метод валидации фрейма
bool PulsarHandler::CheckData(const uint8_t *receivedData, size_t receivedLength, const Frame sentFrame) 
{
  if (receivedLength <= 10) 
  {
    Serial.println("Frame too short");
    return false;
  }

  // ADDRESS
  for (int i = 0; i < 4; i++) 
  {
    if ((receivedData[i] != sentFrame.address[i]) && (sentFrame.address[i] != 0x00)) 
    {
      Serial.println("Invalid address");
      return false;
    }
  }

  // FN
  if (receivedData[4] != sentFrame.fn && receivedData[4] != 0x00) 
  {
    Serial.println("Invalid function code");
    return false;
  }

  // LEN
  if (receivedLength < receivedData[5]) 
  {
    Serial.println("Invalid length");
    return false;
  }

  // ID
  size_t idPositionInSentFrame = sentFrame.len - 4; // Позиция ID в отправленном фрейме
  if (sentFrame.id[0] != receivedData[receivedLength - 4] || 
      sentFrame.id[1] != receivedData[receivedLength - 3]) 
  {
    Serial.println("Invalid ID");
    return false;
  }

  // CRC
  uint16_t receivedCrc = (receivedData[receivedLength - 1] << 8) | receivedData[receivedLength - 2];
  
  uint16_t calculatedCrc = crc16(receivedData, receivedLength - 2);
  
  if (receivedCrc != calculatedCrc) 
  {
    Serial.println("Invalid CRC");
    return false;
  }

  return true;
}

// метод получения сетевого адреса
String PulsarHandler::GetNetAddress()
{
  Frame addressRequest;
  memset(&addressRequest, 0, sizeof(Frame)); // Обнуляем структуру
  String netAddrStr = "";
  
  // Заполняем поля
  addressRequest.address[0] = 0x00;
  addressRequest.address[1] = 0x00;
  addressRequest.address[2] = 0x00;
  addressRequest.address[3] = 0x00;
  addressRequest.fn = 0x0A;
  addressRequest.len = 0x0C; // 12 байт всего
  addressRequest.payload[0] = 0x01;
  addressRequest.payload[1] = 0x00;
  addressRequest.id[0] = 0xC7;
  addressRequest.id[1] = 0x92;
  
  // отправляем запрос на получение сетевого адреса
  SendUart(addressRequest);
  delay(500);

  if (!ReceiveAndProcessData(addressRequest, [this, &netAddrStr](uint8_t* buffer, size_t dataLen) {
    netAddrStr = HandleNetAddress(buffer, dataLen);
  })) 
  {
    Serial.println("Не удалось получить сетевой адрес(");
  }

  delay(1000);
  return netAddrStr;
}

// метод чтения каналов
String PulsarHandler::ReadChannels()
{
  // запрос на чтение каналов
  Frame channels;
  String channelsValuesStr = "";
  memset(&channels, 0, sizeof(Frame));

  channels.address[0] = (netAddress >> 24) & 0xFF;
  channels.address[1] = (netAddress >> 16) & 0xFF;
  channels.address[2] = (netAddress >> 8) & 0xFF;
  channels.address[3] = netAddress & 0xFF;
  channels.fn = 0x01;
  channels.len = 0x0E;
  channels.payload[0] = 0x3F;  // Маска для 6 каналов
  channels.payload[1] = 0x00;
  channels.payload[2] = 0x00;
  channels.payload[3] = 0x00;
  channels.id[0] = 0xFE;
  channels.id[1] = 0xCA;

  SendUart(channels);
  delay(500);

   if (!ReceiveAndProcessData(channels, [this, &channelsValuesStr](uint8_t* buffer, size_t dataLen) {
    channelsValuesStr = HandleChannels(buffer, dataLen);
  })) 
  {
    Serial.println("Не удалось считать каналы(");
  }

  delay(1000);
  return channelsValuesStr;
}

// метод чтения параметров
String PulsarHandler::ReadParams()
{
  //12 22 36 91 04 0A 01 00 1A 35
  Frame dateTimeParam;
  String paramsStr = "";
  memset(&dateTimeParam, 0, sizeof(Frame));

  dateTimeParam.address[0] = (netAddress >> 24) & 0xFF;
  dateTimeParam.address[1] = (netAddress >> 16) & 0xFF;
  dateTimeParam.address[2] = (netAddress >> 8) & 0xFF;
  dateTimeParam.address[3] = netAddress & 0xFF;
  dateTimeParam.fn = 0x04;
  dateTimeParam.len = 0x0A;
  dateTimeParam.id[0] = 0x01;
  dateTimeParam.id[1] = 0x00;

  for (int i = 0; i < paramsCount; i++)
  {
    SendUart(deviceParams[i].frame);
    delay(500);

    int paramIndex = i; // сохраняем индекс для лямбды
    if (!ReceiveAndProcessData(deviceParams[i].frame, [this, paramIndex, &paramsStr](uint8_t* buffer, size_t dataLen) 
    {
      uint64_t payload = GetPayload(buffer, dataLen);
      Serial.print(deviceParams[paramIndex].name);
      Serial.print(": ");
      Serial.print(payload, DEC);
      Serial.print(" ");
      Serial.println(deviceParams[paramIndex].unit);
      paramsStr += String(deviceParams[paramIndex].name) + ": " + String(payload, DEC) + " " + String(deviceParams[paramIndex].unit) + "\n";
    })) 
    {
      Serial.print("Не удалось считать параметр: ");
      Serial.println(deviceParams[i].name);
    }
    delay(100);
  }

  SendUart(dateTimeParam);
  delay(500);

  if (!ReceiveAndProcessData(dateTimeParam, [this, &paramsStr](uint8_t* buffer, size_t dataLen) {
    paramsStr += HandleDateTime(buffer, dataLen);
  })) 
  {
      Serial.println("Не удалось считать дату и время(");
  }

  delay(5000);
  return paramsStr;
}

// метод расчета CRC
uint16_t PulsarHandler::crc16(void const *data, size_t size) 
{
  uint8_t i;
  uint16_t result = 0xFFFF;
  uint8_t const *buf = (uint8_t const *)data;
  while (size--) 
  {
    result ^= *buf++;
    for (i = 0; i < 8; i++)
      result = (result & 1) ? (result >> 1) ^ 0xA001 : result >> 1;
  }
  return result;
}

// метод чтения всех данных со счетчика
String PulsarHandler::ReadData()
{
  netAddressStr = GetNetAddress();
  String result = "";
  result += "\nСетевой адрес: " + netAddressStr + "\n";
  result += ReadChannels();
  result += "\n\n";
  result += ReadParams();
  delay(500);
  return result;
}