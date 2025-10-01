#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include <HardwareSerial.h>
#include <functional>

class PulsarHandler
{
private:
// поля
  HardwareSerial& pulsarUART; // UART для общения МК со счетчиком
  int tx; // tx pin
  int rx; // rx pin
  int channelsCount; // количество каналов счетчика
  int paramsCount; // количество параметров счетчика
  uint32_t netAddress; // сетевой адрес счетчика
  String netAddressStr; // строка сетевого адреса

  // Cтруктура фрейма
  struct Frame 
  {
    uint8_t address[4];
    uint8_t fn;
    uint8_t len;
    uint8_t payload[245];
    uint8_t id[2];
    uint8_t crc[2];
  };

  // структура даты и времени
  struct DateTime
  {
    uint8_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
  };

  // структура данных для параметра
  struct DeviceParam 
  {
    Frame frame;
    const char* name;
    const char* unit;
  };

  DeviceParam* deviceParams; // массив параметров с названиями
// методы
  // метод сборки фрейма
  size_t AssembleFrame(const Frame frame, uint8_t *buffer);
  // метод отправки данных
  void SendUart(const Frame frame);
  // метод получения данных от устройства
  void GetData(uint8_t* buffer, size_t buffer_size);
  // метод для извлечения payload
  uint64_t GetPayload(uint8_t* data, const size_t len);
  // Универсальный метод получения и обработки данных
  bool ReceiveAndProcessData(const Frame frame, std::function<void(uint8_t*, size_t)> handler);
  // Обработчик для извлечения сетевого адреса
  String HandleNetAddress(uint8_t* buffer, size_t dataLen);
  // Обработчик для получения значений каналов
  String HandleChannels(uint8_t* buffer, size_t dataLen);
  // Обработчик для получения даты и времени
  String HandleDateTime(uint8_t* buffer, size_t dataLen);
  // метод для считывания значений каналов
  float* GetChannelsValues(const uint8_t *data, size_t dataLength);
  // метод для получения даты и времени
  DateTime GetCurrentDateTime(const uint8_t* data, size_t dataLen);
  // метод вывода данных
  void PrintData(uint8_t* data, size_t len);
  // метод вывода даты и времени
  String PrintDateTime(const DateTime dateTime);
  // метод валидации фрейма
  bool CheckData(const uint8_t *receivedData, size_t receivedLength, const Frame sentFrame);
  // метод получения сетевого адреса
  String GetNetAddress();
  // метод чтения каналов
  String ReadChannels();
  // метод чтения параметров
  String ReadParams();
  // метод расчета CRC
  uint16_t crc16(void const *data, size_t size);
  // метод инициализации параметров устройства
  void InitDeviceParams();
public:
// методы
  PulsarHandler(HardwareSerial& serial = Serial1); // конструктор
  ~PulsarHandler(); // деструктор
  String ReadData(); // метод чтения всех данных со счетчика
};