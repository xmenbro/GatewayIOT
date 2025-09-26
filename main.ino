
#ifdef Server
#undef Server
#endif

#include "WebConfig.h"

DotLinkApp::WebConfig webConfig;

void setup() 
{
  webConfig.Start();
}

void loop() 
{
  webConfig.Work();
}
