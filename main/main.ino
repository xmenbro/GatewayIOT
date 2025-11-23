#include "WebConfig.h"

WebConfig webConfig;

void setup() 
{
  Serial.begin(115200);
  delay(2000);
  webConfig.Start();
}

void loop() 
{
  webConfig.Work();
}
