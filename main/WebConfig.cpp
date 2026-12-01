#include "WebConfig.h"

// конструктор по умолчанию
WebConfig::WebConfig() : server(80), EEPROMSize(sizeof(Config)), defaultAPSSID("ESP32"), defaultAPPassword("qwerty123"),
previousSendTime(0), isSending(false)
{
}

// метод для сохранения в конфиг
void WebConfig::SaveConfig() 
{
  config.magic = 0xDEADBEEF;
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.put(0, config);
  EEPROM.commit();
  EEPROM.end();
  Serial.println("Конфигурация сохранена в EEPROM");
}

// метод для загрузки данных из конфига
void WebConfig::LoadConfig() 
{
  EEPROM.begin(EEPROM_SIZE);
  EEPROM.get(0, config);
  EEPROM.end();
  
  if (config.magic != 0xDEADBEEF) 
  {
    memset(&config, 0, sizeof(config));
    config.magic = 0xDEADBEEF;
    
    strncpy(config.ap_ssid, DEFAULT_AP_SSID, sizeof(config.ap_ssid) - 1);
    config.ap_ssid[sizeof(config.ap_ssid) - 1] = '\0';
    
    strncpy(config.ap_password, DEFAULT_AP_PASSWORD, sizeof(config.ap_password) - 1);
    config.ap_password[sizeof(config.ap_password) - 1] = '\0';
    
    config.ap_encryption = WIFI_AUTH_WPA_WPA2_PSK;
    
    strncpy(config.client_ssid, "-", sizeof(config.client_ssid) - 1);
    config.client_ssid[sizeof(config.client_ssid) - 1] = '\0';
    
    strncpy(config.client_password, "-", sizeof(config.client_password) - 1);
    config.client_password[sizeof(config.client_password) - 1] = '\0';
    
    config.use_wifi = true;
    config.use_ethernet = false;

    config.use_dhcp = true;

    strncpy(config.device_ip, "-", sizeof(config.device_ip) - 1);
    config.device_ip[sizeof(config.device_ip) - 1] = '\0';

    strncpy(config.mask, "-", sizeof(config.mask) - 1);
    config.mask[sizeof(config.mask) - 1] = '\0';

    strncpy(config.gateway, "-", sizeof(config.gateway) - 1);
    config.gateway[sizeof(config.gateway) - 1] = '\0';

    config.use_udp = false;
    config.use_tcp = true;
  
    strncpy(config.server_ip, "-", sizeof(config.server_ip) - 1);
    config.server_ip[sizeof(config.server_ip) - 1] = '\0';
    config.server_port = 0;

    config.delay = 5;//переодичность отправки данных(СЕК)
    config.input_method = true;//По умолчанию метод ввода датчик
    config.manualData[0] = '-';
    
    SaveConfig(); // Исправлено: saveConfig -> SaveConfig
  }
  
  Serial.println("Конфигурация загружена из EEPROM");
}

// метод для вывода данных из конфига
void WebConfig::PrintConfig() 
{
  Serial.println("=== Текущая конфигурация ===");
  Serial.println("AP SSID: " + String(config.ap_ssid));
  Serial.println("AP Password: " + String(config.ap_password));
  Serial.println("AP Encryption: " + String(config.ap_encryption));
  Serial.println("Client SSID: " + String(config.client_ssid));
  Serial.println("Client Password: " + String(config.client_password));
  Serial.println("Use WiFi: " + String(config.use_wifi ? "Yes" : "No"));
  Serial.println("Use Ethernet: " + String(config.use_ethernet ? "Yes" : "No"));
  Serial.println("Use DHCP: " + String(config.use_dhcp ? "Yes" : "No"));
  Serial.println("Device IP: " + String(config.device_ip));
  Serial.println("Network Mask: " + String(config.mask));
  Serial.println("Gateway: " + String(config.gateway));
  Serial.println("Use TCP: " + String(config.use_tcp ? "Yes" : "No"));
  Serial.println("Use UDP: " + String(config.use_udp ? "Yes" : "No"));
  Serial.println("Server IP: " + String(config.server_ip));
  Serial.println("Server Port:" + String(config.server_port));
  Serial.println("Delay:" + String(config.delay));
  Serial.println("Use Pulsar: " + String(config.input_method ? "Yes" : "No"));
  Serial.println("Manual Data: " + String(config.manualData));
  Serial.println("============================");
}

// метод валидации айпи
bool WebConfig::IsValidIP(const String ip) 
{
  int part1, part2, part3, part4;
  int dots = 0;

  // Проверяем количество точек
  for (int i = 0; i < ip.length(); i++) 
  {
    if (ip[i] == '.') 
      dots++;
    else if (ip[i] < '0' || ip[i] > '9') 
      return false; // Только цифры и точки
  }
  if (dots != 3) 
    return false; // Должно быть ровно 3 точки
  
  int parsed = sscanf(ip.c_str(), "%d.%d.%d.%d", &part1, &part2, &part3, &part4);
  if (parsed != 4) 
    return false; // Должно быть 4 части
  
  // Проверяем диапазоны значений
  if (part1 < 0 || part1 > 255) 
    return false;
  if (part2 < 0 || part2 > 255) 
    return false;
  if (part3 < 0 || part3 > 255) 
    return false;
  if (part4 < 0 || part4 > 255) 
    return false;
  
  return true;
}

// метод конвертации ip в массив byte
byte* WebConfig::ConvertIPToByte(char* ip)
{
  if (ip == nullptr || strlen(ip) == 0) 
    return nullptr;
    
  byte* IPbytes = new byte[4];
  int b1, b2, b3, b4;
    
  int res = sscanf(ip, "%d.%d.%d.%d", &b1, &b2, &b3, &b4);
  if (res == 4) {
    IPbytes[0] = static_cast<byte>(b1);
    IPbytes[1] = static_cast<byte>(b2);
    IPbytes[2] = static_cast<byte>(b3);
    IPbytes[3] = static_cast<byte>(b4);
    return IPbytes;
  }
  
  delete[] IPbytes;
  return nullptr;
}

// метод периодичной отправки данных на сервер по wifi
bool WebConfig::SendDataToServerWifi(String manualData, byte* serverIP)
{
  if (serverIP == nullptr)
    return false;

  bool result = false;
  
  if (config.use_tcp)
  {
    if (!config.input_method)
    {
      result = sender.WiFiTCPSend(manualData, serverIP, config.server_port);
    }
    else
    {
      String data = pulsarHandler.ReadData();
      result = sender.WiFiTCPSend(data, serverIP, config.server_port);
    }
    
    if (result) 
    {
      Serial.println("Отправлено по WiFi TCP");
    }
  }
  else if (config.use_udp)
  {
    if (!config.input_method)
    {
      result = sender.WiFiUDPSend(manualData, serverIP, config.server_port);
    }
    else
    {
      String data = pulsarHandler.ReadData();
      result = sender.WiFiUDPSend(data, serverIP, config.server_port);
    }
    
    if (result) 
    {
      Serial.println("Отправлено по WiFi UDP");
    }
  }

  return result;
}

// метод периодической отправки данных на сервер по eth
bool WebConfig::SendDataToServerEth(String manualData, byte* serverIP)
{
  if (serverIP == nullptr)
    return false;

  bool result = false;
  
  if (config.use_tcp)
  {
    if (!config.input_method)
    {
      result = sender.EthTCPSend(manualData.c_str(), serverIP, config.server_port);
    }
    else
    {
      String data = pulsarHandler.ReadData();
      result = sender.EthTCPSend(data.c_str(), serverIP, config.server_port);
    }
    
    if (result) 
    {
      Serial.println("Отправлено по Ethernet TCP");
    }
  }
  else if (config.use_udp)
  {
    if (!config.input_method)
    {
      result = sender.EthUDPSend(manualData.c_str(), serverIP, config.server_port);
    }
    else
    {
      String data = pulsarHandler.ReadData();
      result = sender.EthUDPSend(data.c_str(), serverIP, config.server_port);
    }
    
    if (result) 
    {
      Serial.println("Отправлено по Ethernet UDP");
    }
  }

  return result;
}

// Обработчик главной страницы
void WebConfig::HandleRoot() 
{
  String locIP = "";
  if (WiFi.status() == WL_CONNECTED)
    locIP = WiFi.localIP().toString();
  else if(sender.IsEthConnected())
    locIP = Ethernet.localIP().toString();

  String htmlPage = R"=====(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <title>ESP32 network config</title>
</head>
<body>
    <h1>Сетевые настройки</h1>
    <p>Текущий IP: )=====" + locIP + R"=====(</p>
    <form action="/ap_settings" method="POST">
      <fieldset style="margin-bottom: 20px;">
          <legend style="font-weight: bold;">Настройка точки доступа Wi-Fi</legend>
          <label>Имя сети:</label><br>
          <input type="text" id="wifiName" name="wifiName" required maxlength="32" value=")=====" + String(config.ap_ssid) + R"=====("><br><br>
          <label>Тип шифрования:</label><br>
          <select id="typeEncrypt" name="typeEncrypt" required>
              <option value="WIFI_AUTH_OPEN">Без шифрования</option>
              <option value="WIFI_AUTH_WPA_WPA2_PSK">Шифрование WPA/WPA2</option>
              <option value="WIFI_AUTH_WPA3_PSK">Шифрование WPA3</option>
          </select><br><br>
          <label>Пароль:</label><br>
          <input type="text" id="password" name="password" required maxlength="64" minlength="8" value=")=====" + String(config.ap_password) + R"=====("><br><br>

          <button type="submit">Сохранить</button>
          <button type="reset">Отмена</button>
        </fieldset>
      </form>

      <script>
      document.addEventListener('DOMContentLoaded', function() 
      {
          const currentEncryptionValue = )=====" + String(config.ap_encryption) + R"=====(;
          
          function getEncryptionString(value) 
          {
              switch(parseInt(value)) 
              {
                  case 0: return "WIFI_AUTH_OPEN";
                  case 2: return "WIFI_AUTH_WPA_WPA2_PSK";
                  case 3: return "WIFI_AUTH_WPA_WPA2_PSK";
                  case 4: return "WIFI_AUTH_WPA_WPA2_PSK";
                  case 6: return "WIFI_AUTH_WPA3_PSK";
                  case 7: return "WIFI_AUTH_WPA3_PSK";
                  default: return "WIFI_AUTH_WPA_WPA2_PSK";
              }
          }
          
          const currentEncryption = getEncryptionString(currentEncryptionValue);
          
          const select = document.getElementById('typeEncrypt');
          if (select && currentEncryption) 
          {
              select.value = currentEncryption;
          }
      });
      </script>
    
    <form action="/client_settings" method="POST">
      <fieldset style="margin-bottom: 20px;">
          <legend style="font-weight: bold;">Настройка Wi-Fi клиента</legend>
          <label for="wifiList">Доступные сети:</label><br>
          <select id="wifiList" name="wifiList">
          )=====" + wifiOptions + R"=====(
          </select><br><br>
          <label for="passwordClient">Пароль:</label><br>
          <input type="text" id="passwordClient" name="passwordClient" required minlength="8" maxlength="64"><br><br>

          <button type="submit">Сохранить</button>
          <button type="reset">Отмена</button>
      </fieldset>
    </form>

    <script>
      document.addEventListener('DOMContentLoaded', function() 
      {
        const currentClientSSID = ")=====" + String(config.client_ssid) + R"=====(";
        
        // Устанавливаем выбранную сеть в select
        const wifiSelect = document.getElementById('wifiList');
        if (wifiSelect && currentClientSSID && currentClientSSID !== '-' && currentClientSSID !== '') 
        {
            // Ищем option с соответствующим значением
            for (let i = 0; i < wifiSelect.options.length; i++) 
            {
                if (wifiSelect.options[i].value === currentClientSSID) 
                {
                    wifiSelect.selectedIndex = i;
                    break;
                }
            }
            
            // Если не нашли в списке, добавляем как дополнительную опцию
            if (wifiSelect.value !== currentClientSSID) 
            {
                const option = document.createElement('option');
                option.value = currentClientSSID;
                option.textContent = currentClientSSID + ' (сохраненная)';
                option.selected = true;
                wifiSelect.appendChild(option);
            }
        }
    });
    </script>

    <form action="/data_settings" method="POST">
      <fieldset>
          <legend style="font-weight: bold;">Настройка передачи данных</legend>
          <label>Тип среды передачи данных:</label><br>
          <input type="radio" id="wifi" name="connection" value="wifi">
          <label for="wifi">WiFi</label><br>

          <input type="radio" id="ethernet" name="connection" value="ethernet">
          <label for="ethernet">Ethernet</label><br><br>

          <select id="ipType" name="ipType" onchange="toggleFields()">
                <option value="staticIp">Статический IP</option>
                <option value="dynamicIp">Динамический IP</option>
            </select><br><br>

            <div id="hiddenFields" style="display:none">
                <label>Ip адрес устройства</label><br>
                <input type="text" id="localIP" name="localIP" maxlength="15" value=")=====" + String(config.device_ip) + R"=====("><br><br>
                <label>Маска сети</label><br>
                <input type="text" id="mask" name="mask" maxlength="15" value=")=====" + String(config.mask) + R"=====("><br><br>
                <label>Шлюз</label><br>
                <input type="text" id="gateway" name="gateway" maxlength="15" value=")=====" + String(config.gateway) + R"=====("><br><br>
            </div>

            <script>
                function toggleFields(){
                    var ipType = document.getElementById("ipType").value;
                    var hiddenFields = document.getElementById("hiddenFields");

                    if(ipType == "staticIp"){
                        hiddenFields.style.display = "block";
                    }else{
                        hiddenFields.style.display = "none";
                    }
                }
            </script> 
          
          <label>Протокол передачи:</label><br>
          <input type="radio" id="tcp" name="protocol" value="tcp">
          <label for="tcp">TCP</label><br>

          <input type="radio" id="udp" name="protocol" value="udp">
          <label for="udp">UDP</label><br><br>

          <label>IP адрес сервера:</label><br>
          <input type="text" id="ipServer" name="ipServer" maxlength="15" required value=")=====" + String(config.server_ip) + R"=====(">
          <input type="number" id="portServer" name="portServer" min="0" max="65535" required value=")=====" + String(config.server_port) + R"=====("><br><br>
          
          <label>Переодичность отправки данных (сек):</label><br>
          <input type="number" id="periodDataSending" name="periodDataSending" max="180" min="1" required value=")=====" + String(config.delay) + R"=====("><br><br>

          <button type="submit">Сохранить</button>
          <button type="reset">Отмена</button>
      </fieldset>
    </form>

    <script>
      document.addEventListener('DOMContentLoaded', function() 
      {
          // Соединение: WiFi или Ethernet
          const useWifi = )=====" + String(config.use_wifi) + R"=====(;
          if (useWifi) {
              document.querySelector('input[name="connection"][value="wifi"]').checked = true;
          } else {
              document.querySelector('input[name="connection"][value="ethernet"]').checked = true;
          }
          
          // Протокол: TCP или UDP
          const useTcp = )=====" + String(config.use_tcp) + R"=====(;
          if (useTcp) {
              document.querySelector('input[name="protocol"][value="tcp"]').checked = true;
          } else {
              document.querySelector('input[name="protocol"][value="udp"]').checked = true;
          }

          // Использование DHCP 
          const useDhcp = )=====" + String(config.use_dhcp) + R"=====(;
          const ipTypeSelect = document.getElementById('ipType');
          if(ipTypeSelect) {
            if(useDhcp){
                ipTypeSelect.value = "dynamicIp";
            } else{
                ipTypeSelect.value = "staticIp";
                toggleFields(); // Показать поле для статического IP
            }
          }
      });
    </script>

    <form action="/data_source" method="POST">
        <fieldset>
            <legend style="font-weight: bold;">Настройки источника данных</legend>
            <label>Способ ввода данных:</label><br>
            <select id="inputMethod" name="inputMethod" onchange="toggleInputManualData()">
                <option value="manual">Вручную</option>
                <option value="pulsar">Датчик</option>
            </select><br><br>
            <div id="manualDataField" style="display:none">
              <label>Поле для ввода данных:</label><br>
              <textarea id="inputManualData" name="inputManualData">)=====" + config.manualData + R"=====(</textarea><br><br>
            </div>
            <script>
            function toggleInputManualData(){
                var inputMethod = document.getElementById("inputMethod").value;
                var manualDataField = document.getElementById("manualDataField");
                if(inputMethod == "manual"){
                    manualDataField.style.display = "block";
                }else{
                    manualDataField.style.display = "none";
                }
            }
            </script>

            <button type="submit">Сохранить</button>
            <button type="reset">Отмена</button>
        </fieldset>
    </form>

    <script>
        const inputMethod = )=====" + String(config.input_method) + R"=====(;
        const inputMethodSelect = document.getElementById('inputMethod');
        if(inputMethodSelect) {
            if(inputMethod){
                inputMethodSelect.value = "pulsar";
            } else{
                inputMethodSelect.value = "manual";
                toggleInputManualData(); // Показать поле для ручного ввода
            }
        }
    </script>

</body>
</html>
)=====";

  server.send(200, "text/html; charset=UTF-8", htmlPage);
}

// обработчик настроек точки доступа
void WebConfig::HandleAPSettings() 
{
  String networkNameAccessPoint = server.arg("wifiName");
  String typeEncryptAccessPoint = server.arg("typeEncrypt");
  String passwordAccessPoint = server.arg("password");
  String response;

  // Сохранение в конфигурацию
  strncpy(config.ap_ssid, networkNameAccessPoint.c_str(), sizeof(config.ap_ssid));
  strncpy(config.ap_password, passwordAccessPoint.c_str(), sizeof(config.ap_password));
  
  // Преобразование типа шифрования
  if (typeEncryptAccessPoint == "WIFI_AUTH_OPEN") 
    config.ap_encryption = WIFI_AUTH_OPEN;
  else if (typeEncryptAccessPoint == "WIFI_AUTH_WEP") 
    config.ap_encryption = WIFI_AUTH_WEP;
  else if (typeEncryptAccessPoint == "WIFI_AUTH_WPA_WPA2_PSK") 
    config.ap_encryption = WIFI_AUTH_WPA_WPA2_PSK;
  else if (typeEncryptAccessPoint == "WIFI_AUTH_WPA2_ENTERPRISE")
    config.ap_encryption = WIFI_AUTH_WPA2_ENTERPRISE;
  else if (typeEncryptAccessPoint == "WIFI_AUTH_WPA3_PSK") 
    config.ap_encryption = WIFI_AUTH_WPA3_PSK;
  else 
    config.ap_encryption = WIFI_AUTH_WPA_WPA2_PSK;
  
  SaveConfig();
  Serial.println("=== Настройки сохранены ===");
  PrintConfig();
  
  response = R"=====(
    <!DOCTYPE html>
    <html>
    <head>
        <meta charset="UTF-8">
        <meta http-equiv="refresh" content="3;url=/">
        <title>ESP32</title>
    </head>
    <body>
        <h1>Настройки точки доступа сохранены!</h1>
        <p>Перезагрузка через 3 секунды...</p>
        <p>Новое имя сети: )=====" + String(config.ap_ssid) + R"=====(</p>
    </body>
    </html>
    )=====";

  server.send(200, "text/html; charset=UTF-8", response);

  delay(3000);
  ESP.restart();
}

// обработчик настроек вайфай клиента
void WebConfig::HandleClientSettings() 
{
  String ssidClient = server.arg("wifiList");
  String passwordWifiClient = server.arg("passwordClient");
  String response;

  // проверки
  if(ssidClient == "")
  {
    response = R"=====(
      <!DOCTYPE html>
      <html>
      <head>
          <meta charset="UTF-8">
          <meta http-equiv="refresh" content="3;url=/">
          <title>ESP32</title>
      </head>
      <body>
          <h1>Выберете сеть!</h1>
      </body>
      </html>
      )=====";

      server.send(200, "text/html; charset=UTF-8", response);
      return;
  }

  // Сохранение в конфигурацию
  strncpy(config.client_ssid, ssidClient.c_str(), sizeof(config.client_ssid));
  strncpy(config.client_password, passwordWifiClient.c_str(), sizeof(config.client_password));
  
  SaveConfig();
  Serial.println("=== Настройки сохранены ===");
  PrintConfig();

  response = R"=====(
      <!DOCTYPE html>
      <html>
      <head>
          <meta charset="UTF-8">
          <meta http-equiv="refresh" content="3;url=/">
          <title>ESP32</title>
      </head>
      <body>
          <h1>Настройки сохранены!</h1>
      </body>
      </html>
      )=====";
  server.send(200, "text/html; charset=UTF-8", response);
  delay(3000);
  ESP.restart();

}

// обработчик настроек передачи данных
void WebConfig::HandleDataSettings() 
{
  String connectionType = server.arg("connection");
  String protocolType = server.arg("protocol");
  String ipAdressServer = server.arg("ipServer");
  String portServer = server.arg("portServer");
  String ipType = server.arg("ipType");
  String deviceIp = server.arg("localIP");
  String networkMask = server.arg("mask");
  String gateway = server.arg("gateway");
  String delaySend = server.arg("periodDataSending");
  String response;
  bool prevWifi = config.use_wifi;
  bool prevEth = config.use_ethernet;
  bool prevDhcp = config.use_dhcp;

  // Проверки
  if (!IsValidIP(ipAdressServer))
  {
    response = R"=====(
        <!DOCTYPE html>
        <html>
        <head>
            <meta charset="UTF-8">
            <meta http-equiv="refresh" content="3;url=/">
            <title>ESP32</title>
        </head>
        <body>
            <h1>Неверный формат IP адреса!</h1>
            <p>Адрес должен быть в формате XXX.XXX.XXX.XXX</p>
            <p>Каждая часть должна быть от 0 до 255</p>
        </body>
        </html>
        )=====";

    server.send(200, "text/html; charset=UTF-8", response);
    return;
  }

  config.use_wifi = (connectionType == "wifi");
  config.use_tcp = (protocolType == "tcp");
  config.use_ethernet = (connectionType == "ethernet");
  config.use_dhcp = (ipType == "dynamicIp");

  // Обработка IP устройства
  if (config.use_dhcp) 
  {
    // Очищаем при DHCP
    strncpy(config.device_ip, "-", sizeof(config.device_ip));
    strncpy(config.mask, "-", sizeof(config.mask));
    strncpy(config.gateway, "-", sizeof(config.gateway));
  } 
  else 
  {
    strncpy(config.device_ip, deviceIp.c_str(), sizeof(config.device_ip));
    strncpy(config.mask, networkMask.c_str(), sizeof(config.mask));
    strncpy(config.gateway, gateway.c_str(), sizeof(config.gateway));
  }
  
  config.server_port = (uint16_t)portServer.toInt();
  config.use_udp = (protocolType == "udp");
  strncpy(config.server_ip, ipAdressServer.c_str(), sizeof(config.server_ip));
  config.delay = (uint8_t)delaySend.toInt();

  SaveConfig();
  Serial.println("=== Настройки сохранены ===");
  PrintConfig();

  response = R"=====(
      <!DOCTYPE html>
      <html>
      <head>
          <meta charset="UTF-8">
          <meta http-equiv="refresh" content="3;url=/">
          <title>ESP32</title>
      </head>
      <body>
          <h1>Настройки передачи данных сохранены!</h1>
      </body>
      </html>
      )=====";
  server.send(200, "text/html; charset=UTF-8", response);

  if ((config.use_ethernet != prevEth) || (config.use_wifi != prevWifi) || (config.use_dhcp != prevDhcp))
  {
    delay(3000);
    ESP.restart();
  }
}

// обработчик настроек источника данных
void WebConfig::HandleDataSource()
{
  String inputMethod = server.arg("inputMethod");
  String inputManualData = server.arg("inputManualData");
  
  config.input_method = (inputMethod == "pulsar");
  //config.manualData = inputManualData;
  strncpy(config.manualData, inputManualData.c_str(), sizeof(config.manualData) - 1);
  config.manualData[sizeof(config.manualData) - 1] = '\0';
  SaveConfig();
  Serial.println("=== Настройки сохранены ===");
  PrintConfig();

  String response = R"=====(
      <!DOCTYPE html>
      <html>
      <head>
          <meta charset="UTF-8">
          <meta http-equiv="refresh" content="3;url=/">
          <title>ESP32</title>
      </head>
      <body>
          <h1>Настройки источника данных сохранены!</h1>
      </body>
      </html>
      )=====";
  server.send(200, "text/html; charset=UTF-8", response);
}

// метод запуска сервера и инициализации
void WebConfig::Start()
{
  // Загрузка конфигурации
  LoadConfig();
  PrintConfig();
  pulsarHandler.Begin();

  //поиск доступных сетей
  wifiOptions = "<option value=\"\">---Выберите сеть---</option>";
  int n = WiFi.scanNetworks();
  if (n == 0) 
  {
    wifiOptions += "<option value=\"\">Сети не найдены</option>";
  } 
  else 
  {
    for (int i = 0; i < n; ++i) 
    {
      wifiOptions += "<option value=\"" + WiFi.SSID(i) + "\">" + WiFi.SSID(i) + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
    }
  }

  // Запуск точки доступа
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(config.ap_ssid, config.ap_password, 1, false, 4, false, config.ap_encryption);
  
  IPAddress localIP(192,168,2,1);
  IPAddress gateway(192,168,2,1);
  IPAddress subnet(255,255,255,0);
  WiFi.softAPConfig(localIP, gateway, subnet);

  // Настройка веб-сервера
  server.on("/", std::bind(&WebConfig::HandleRoot, this));
  server.on("/ap_settings", HTTP_POST, std::bind(&WebConfig::HandleAPSettings, this));
  server.on("/client_settings", HTTP_POST, std::bind(&WebConfig::HandleClientSettings, this));
  server.on("/data_settings", HTTP_POST, std::bind(&WebConfig::HandleDataSettings, this));
  server.on("/data_source", HTTP_POST, std::bind(&WebConfig::HandleDataSource, this));

  server.begin();
  Serial.println("Веб сервер запущен!");
  Serial.print("AP IP адрес: ");
  Serial.println(WiFi.softAPIP());

  //подключаемся к интернету
  byte* deviceIP = ConvertIPToByte(config.device_ip);
  byte* networkMask = ConvertIPToByte(config.mask);
  byte* gtw = ConvertIPToByte(config.gateway);

  if (config.use_wifi)
  {
    sender.ConnectWifi(config.client_ssid, config.client_password, config.use_dhcp, deviceIP, networkMask, gtw);
    if (WiFi.status() == WL_CONNECTED)
      Serial.println("Подключение к Wi-Fi успешно!");
  }
  else if(config.use_ethernet)
  {
    sender.ConnectEth(config.use_dhcp, deviceIP, networkMask, gtw);
    if (sender.IsEthConnected())
      Serial.println("Подключение к Ethernet успешно!");
  }

  delete[] deviceIP;
  delete[] networkMask;
  delete[] gtw;
}

// задача работы сервера
void WebConfig::HandleServerTask()
{
  while(true)
  {
    server.handleClient();
    delay(10);
  }
}

// задача обработки данных
void WebConfig::OperateDataTask()
{
  // Неблокирующая периодическая отправка данных
  while(true)
  {
    unsigned long currentTime = millis();
  
    if (currentTime - previousSendTime >= config.delay * 1000UL) 
    {
      previousSendTime = currentTime;

      // Используем все настройки и отправляем данные на сервер
      byte* serverIP = ConvertIPToByte(config.server_ip);

      if (config.use_wifi && WiFi.status() == WL_CONNECTED) 
      {
        if (!SendDataToServerWifi(String(config.manualData), serverIP)) 
        {
          Serial.println("Не удалось отправить данные по WiFi");
        }
      } 
      else if (config.use_ethernet && sender.IsEthConnected()) 
      {
        if (!SendDataToServerEth(String(config.manualData), serverIP)) 
        {
          Serial.println("Не удалось отправить данные по Ethernet");
        }
      }

      delete[] serverIP;
    }
    delay(100);
  }
}