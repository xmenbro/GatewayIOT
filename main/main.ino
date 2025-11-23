#include "WebConfig.h"

WebConfig webConfig;

// Определяем задачи
TaskHandle_t handleServer;
TaskHandle_t operateData;

// функции обертки
static void HandleServerWrapper(void* parameters)
{
  webConfig.HandleServerTask();
}

static void HandleOperateData(void* parameters)
{
  webConfig.OperateDataTask();
}

void setup() 
{
  Serial.begin(115200);
  delay(2000);
  webConfig.Start();
  delay(500);

  // Создаем задачу для 0 ядра
  xTaskCreatePinnedToCore(
    HandleServerWrapper,
    "handleServer",
    10000,
    NULL,
    1,
    &handleServer,
    0
  );
  delay(500);
  // Создаем задачу для 1 ядра
  xTaskCreatePinnedToCore(
    HandleOperateData,
    "operateData",
    10000,
    NULL,
    1,
    &operateData,
    1
  );
}

void loop() 
{
}