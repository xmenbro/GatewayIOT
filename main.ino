#include "ServerWeb.h"

DotLinkApp::ServerWeb webServ;

void setup() 
{
  webServ.Start();
}

void loop() 
{
  webServ.Work();
}
