#include "Server.h"

void setup() 
{
  Server webServ;
  webServ.Start();
}

void loop() 
{
  webServ.Work();
}
