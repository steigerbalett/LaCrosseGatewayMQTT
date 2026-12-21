#define PROGNAME         "LaCrosseITPlusReader.Gateway"
#define PROGVERS         "1.39.57b4"

#define RFM1_SS          15
#define RFM2_SS          2
#define RFM3_SS          0
#define LED_PIN          16

// Arduino / ESP8266 libs
#include "Arduino.h"
#include "SPI.h"
#include "Wire.h"
#include "EEPROM.h"
#include "IPAddress.h"
#include "ESP8266WiFiType.h"
#include "ESP8266WiFi.h"
#include "WiFiClient.h"
#include "ESP8266WebServer.h"
#include "pins_arduino.h"
#include "ESP8266HTTPClient.h"
#include "ESP8266httpUpdate.h"
#include "WiFiUdp.h"
#include "ESP8266mDNS.h"
#include "ArduinoOTA.h"
#include "Ticker.h"
#include "DebugHelper.h"

#include <PubSubClient.h>         //MQTT server library

#include <time.h>

// Other libs
#include "ArrayList.h"
#include "BMP180.h"
#include "RFMxx.h"
#include "SensorBase.h"
#include "LaCrosse.h"
#include "EMT7110.h"
#include "TX38IT.h"
#include "WSBase.h"
#include "WS1080.h"
#include "TX22IT.h"
#include "WT440XH.h"
#include "CustomSensor.h"
#include "LevelSenderLib.h"
#include "UniversalSensor.h"
#include "ESPTools.h"
#include "TypedQueue.h"
#include "HashMap.h"
#include "HTML.h"
#include "DHTxx.h"
#include "I2CBase.h"
#include "BMP280.h"
#include "BME280.h"
#include "BME680.h"
#include "BH1750.h"
#include "LM75.h"
#include "EC3000.h"
#include "EC3000Tracker.h"
#include "ESP8266OTA.h"
#include "SC16IS750.h"
#include "SubProcessor.h"
#include "OLED.h"
#include "OLEDFonts.h"
#include "MCP23008.h"
#include "DigitalPorts.h"
#include "SHT75.h"
#include "PCA301Plug.h"
#include "PCA301.h"
#include "PCA301PlugList.h"
#include "ESP8266SoftSerial.h"
#include "XBM.h"
#include "AlarmHandler.h"
#include "Logger.h"
#include "SerialPortFlasher.h"
#include "AccessPoint.h"
#include "CaptivePortal.h"
#include "WebFrontend.h"
#include "DataPort.h"
#include "Settings.h"
#include "StateManager.h"
#include "OTAUpdate.h"
#include "FirmwareInfo.h"
#include "OwnSensors.h"
#include "SerialBridge.h"
#include "SoftSerialBridge.h"
#include "Nextion.h"
#include "Display.h"
#include "DisplayAreas.h"
#include "DisplayValues.h"
#include "HardwarePageBuilder.h"
#include "Watchdog.h"
#include "AnalogPort.h"

extern "C" {
  #include "ets_sys.h"
  #include "os_type.h"
  #include "osapi.h"
  #include "mem.h"
  #include "user_interface.h"
  #include "cont.h"
  #include <lwip/dns.h>
  void ets_delay_us(uint32_t us);
}

/* Configuration of NTP */
#define MY_NTP_SERVER "de.pool.ntp.org"           
#define MY_TZ "CET-1CEST,M3.5.0/02,M10.5.0/03"

// The following settings can also be set from FHEM
#define ENABLE_ACTIVITY_LED    1         // <n>a       set to 0 if the blue LED bothers
                                         // <n,d>b     Alert n beeps for d seconds
unsigned long DATA_RATE_S1   = 17241ul;  // <n>c       use one of the possible data rates (for transmit on RFM #1)
bool DEBUG                   = 0;        // <n>d       set to 1 to see debug messages
                                         // <8266>e    Clear EEPROM
                                         // <8377>e    Reboot
unsigned long INITIAL_FREQ   = 868310;   // <n>f       initial frequency in kHz (5 kHz steps, 860480 ... 879515) - initial value was: 868300
                                         // <n>g       get Information: 1 = settings
                                         // <n>h       Altitude
                                         // <n,f,i>i   Init PCA for Radio #<n> to <m>MHz and <i>s Interval
byte TOGGLE_MODE_R1          = 3;        // <n>m       bits 1: 17.241 kbps, 2 : 9.579 kbps, 4 : 8.842 kbps, 8 : 20.000 kbps (for RFM #1)
byte TOGGLE_MODE_R2          = 3;        // <n>M       bits 1: 17.241 kbps, 2 : 9.579 kbps, 4 : 8.842 kbps, 8 : 20.000 kbps (for RFM #2)
byte TOGGLE_MODE_R3          = 3;        // <n>#<x>m   bits 1: 17.241 kbps, 2 : 9.579 kbps, 4 : 8.842 kbps, 8 : 20.000 kbps (for RFM #3)
byte TOGGLE_MODE_R4          = 3;        // <n>#<x>m   bits 1: 17.241 kbps, 2 : 9.579 kbps, 4 : 8.842 kbps, 8 : 20.000 kbps (for RFM #4)
byte TOGGLE_MODE_R5          = 3;        // <n>#<x>m   bits 1: 17.241 kbps, 2 : 9.579 kbps, 4 : 8.842 kbps, 8 : 20.000 kbps (for RFM #5)

                                         // <n>o       set HF-parameter e.g. 50305o for RFM12 or 1,4o for RFM69
byte PASS_PAYLOAD            = 0;        // <n>p       transmitted the payload on the serial port 1: all, 2: only undecoded data
unsigned long DATA_RATE_R1   = 17241ul;  // <n>r       use one of the possible data rates (for RFM #1)
unsigned long DATA_RATE_R2   = 9579ul;   // <n>R       use one of the possible data rates (for RFM #2)
unsigned long DATA_RATE_R3   = 8842ul;   // <n>#<x>r   use one of the possible data rates (for RFM #3)
unsigned long DATA_RATE_R4   = 20000ul;  // <n>#<x>r   use one of the possible data rates (for RFM #4)
unsigned long DATA_RATE_R5   = 111ul;    // <n>#<x>r   use one of the possible data rates (for RFM #5)


                                         // <x,x,...>s Send to PCA301 (must be 10 byte)
                                         // <x,x,...>S Send to CustomSensor

uint16_t TOGGLE_INTERVAL_R1  = 30;        // <n>t       0=no toggle, else interval in seconds (for RFM #1)
uint16_t TOGGLE_INTERVAL_R2  = 0;        // <n>T       0=no toggle, else interval in seconds (for RFM #2)
uint16_t TOGGLE_INTERVAL_R3  = 0;        // <n>#<x>t   0=no toggle, else interval in seconds (for RFM #3)
uint16_t TOGGLE_INTERVAL_R4  = 0;        // <n>#<x>t   0=no toggle, else interval in seconds (for RFM #4)
uint16_t TOGGLE_INTERVAL_R5  = 0;        // <n>#<x>t   0=no toggle, else interval in seconds (for RFM #5)

                                         // <xxxx>u    Send xxxx to SubProcessor
                                         // v          show version
bool USE_WIFI                = 1;        // <n>w       0=no wifi
                                         // x          test command 
uint16_t ANALYZE_FRAMES      = 1;        // <n>z       set to 1 to display analyzed frame data instead of the normal data
uint32_t KVINTERVAL          = 10;       //            interval for KV-transmision
uint32_t OSINTERVAL          = 10;       //            interval for own sensors transmision

bool USE_SERIAL              = 1;        //            0=do not send sensor data on the serial
bool DEBUG_PCA301            = 0;        //            debug PCA301

// wifi settings
#define FRONTEND_PORT          80        // Port for the Web frontend
#define DATA_PORT1             81        // Port for data
#define DATA_PORT2             82        // Port for data
#define DATA_PORT3             83        // Port for data
#define OTA_PORT               8266
IPAddress AP_IP              = IPAddress(192, 168, 4, 1);
IPAddress AP_SUBNET          = IPAddress (255, 255, 255, 0);

byte AddOnPinHandler(byte command, byte pin, byte value);

IPAddress ipAddr;
unsigned char macAddr[6];
unsigned char bssid[6];
int channel = 0;
int rssi = -999;

Logger logger;


// --- Variables -------------------------------------------------------------------------------------------------------
#define TIME_SEC_BETWEEN_PUBLISH 20

#define USE_MQTT_Pubsub
#ifdef USE_MQTT_Pubsub
  WiFiClient espClient;
  PubSubClient client(espClient);
  unsigned long lastMsg = 0;
  #define MSG_BUFFER_SIZE  (200)
  char msg[MSG_BUFFER_SIZE];
  int value = 0;
  unsigned long secBetweenPublish = TIME_SEC_BETWEEN_PUBLISH;

  char mqtt_server[40] = "";
  int mqtt_port = 1883;
  char mqtt_user[40] = "";
  char mqtt_password[64] = "";
  String mqttTopicBaseGW = "lacrossegateway";
  bool haDiscovery = true;                    // Home Assistant MQTT discovery
  #define HA_DISCOVERY_PREFIX "homeassistant"
  #define MQTT_JSON_SIZE 640                  // discovery and status messages, built on the stack
  #define MQTT_STATUS_INTERVAL_MS 300000UL    // <topic>/status every 5 minutes
  unsigned int mqttConnects = 0;
  bool mqttStatusPending = false;
  bool gatewayDiscoveryPending = false;
  unsigned long lastMqttStatus = 0;
  String gatewayName = "LaCrosseGateway";
#endif

static String getLocalTimeString() {
  time_t now = time(nullptr);
  struct tm *ti = localtime(&now);
  char buf[30];
  strftime(buf, sizeof(buf), "%d/%m/%Y %H:%M:%S", ti);
  return String(buf);
}

static void LogBssid(uint8_t *b) {
  char obuf[4];
  for (int i = 0; i < 6; i++) {
    itoa(b[i], obuf, 16);
    logger.print(String(obuf));
    if (i < 5) logger.print(F(":"));
  }
  logger.println("");
}

struct RadioToggleState {
  bool     enabled;
  String   type;
  long     freqKHz;
  String   fixedDataRate;
  uint8_t  toggleMask;
  uint32_t toggleIntervalS;
  uint8_t  toggleIndex;
  uint32_t lastToggleMs;
  byte     mode;             // 0 = LaCrosse (data rates), 1 = EC3000, 2 = PCA301
  word     pcaIntervalS;
};
RadioToggleState g_radio[5];

byte scanWifi(String ctSSID) {
  memset(bssid, 0, 6);
  rssi = -999;
  byte numSsid = WiFi.scanNetworks();
  int corrSsidCnt = 0;
  uint8_t *thisBssid;
  
  logger.println(String(F("Number of all SSIDs: ")) + String(numSsid));
  for (int thisNet = 0; thisNet<numSsid; thisNet++) {
    logger.println(String(F("SSID found: ")) + WiFi.SSID(thisNet));
    if (!strcmp(WiFi.SSID(thisNet).c_str(), ctSSID.c_str())) {
      corrSsidCnt++;
      
      thisBssid = WiFi.BSSID(thisNet);
      (void)thisBssid;
      logger.print(String(F("SSID ")) + ctSSID + F(" found on ch: ") + String(WiFi.channel(thisNet)) + F(", rssi: ") + String(WiFi.RSSI(thisNet))+ F(", bssid: "));
      LogBssid(WiFi.BSSID(thisNet));
      logger.println(F(" ,thisNet: ") + String(thisNet));
      logger.print(String(F("Last rssi: ")) + String(rssi));
  
      if (WiFi.RSSI(thisNet) > rssi) {
        logger.println(F("New bssid copied!"));
        memcpy(bssid, WiFi.BSSID(thisNet), 6);
        channel = WiFi.channel(thisNet);
        rssi = WiFi.RSSI(thisNet);
      }
    }
  }
  return corrSsidCnt;
}

unsigned long lastToggleR1 = 0;
unsigned long lastToggleR2 = 0;
unsigned long lastToggleR3 = 0;
unsigned long lastToggleR4 = 0;
unsigned long lastToggleR5 = 0;
unsigned long commandData[32];
byte commandDataPointer = 0;
ESPTools esp(LED_PIN);
SC16IS750 sc16is750 = SC16IS750(SC16IS750_MODE_I2C, 0x90);
SC16IS750 sc16is750_2 = SC16IS750(SC16IS750_MODE_I2C, 0x92);

RFMxx rfm1(13, 12, 14, RFM1_SS);
RFMxx rfm2(13, 12, 14, RFM2_SS);
RFMxx rfm3(13, 12, 14, RFM3_SS);
RFMxx rfm4(13, 12, 14, 0, -1, AddOnPinHandler);
RFMxx rfm5(13, 12, 14, 1, -1, AddOnPinHandler);
RFMxx *rfms[5] = { &rfm1, &rfm2, &rfm3, &rfm4, &rfm5 };

AlarmHandler alarm(7, AddOnPinHandler);

OwnSensors ownSensors;
WebFrontend *frontend = nullptr; // Instanziiert in setup() nach WiFi-Init
DataPort dataPort1;
DataPort dataPort2;
DataPort dataPort3;
AccessPoint accessPoint (AP_IP, AP_IP, AP_SUBNET, "LaCrosseGateway");
StateManager stateManager;
PCA301 *pca301 = nullptr;                  // created by the PCA301 init command (<n>x), saves ~0.7 KB without PCA301
bool pca301Logging = false;
// PCA301 plugs seen with values (channel for switching via MQTT), table created with the first values
#define MAX_PCA301_ENTRIES 16
struct Pca301Entry { byte ID[3]; byte Channel; bool Discovered; };
Pca301Entry *pca301Entries = nullptr;
byte pca301EntryCount = 0;

static bool Pca301Active() {
  return pca301 != nullptr && pca301->IsInitialized();
}
ESP8266OTA ota;
unsigned int lastOtaProgress;
SubProcessor subProcessor(&sc16is750, 5, "addon.hex");
SerialBridge serialBridge(&sc16is750, 5, "addon.hex");
SubProcessor subProcessor2(&sc16is750_2, 5, "addon2.hex");
SerialBridge serialBridge2(&sc16is750_2, 5, "addon2.hex");
bool useSerialBridge = false;
bool useSerialBridge2 = false;
SoftSerialBridge softSerialBridge;
Nextion nextion;
DHTxx dht;
Ticker ticker;
Display display;
DigitalPorts digitalPorts;
unsigned long lastSensorMeasurement = 0;
unsigned long lastSensorTransmission = 0;
bool dataPort1Connected = false;
bool dataPort2Connected = false;
bool dataPort3Connected = false;
bool bridge1Connected = false;
bool bridge2Connected = false;
bool bridge3Connected = false;
Watchdog watchdog;
SerialPortFlasher serialPortFlasher;
AnalogPort analogPort;
bool logIsCleared = false;
bool mqttEnabled = false;
// created on the first EC3000 frame: without EC3000 the tables need no memory
EC3000Tracker *ec3000Tracker = nullptr;
String ec3000NamesSetting;
uint32_t laCrosseDiscovered[2] = {0, 0};   // LaCrosse IDs 0-63: Home Assistant discovery sent in this MQTT connection
uint32_t laCrosseDiscovered2[2] = {0, 0};  // the same for the entity of the second channel (temp2)
String lacrosseNamesSetting;               // "1A=Wohnzimmer, 2B=Keller", parsed on demand
bool lacrosseNameTopics = false;           // MQTT topics <topic>/<name>/... instead of <topic>/<ID>/... for named sensors

// Battery change: a LaCrosse sensor gets a new random ID with new batteries.
// The ID received from the radio is mapped to the ID the sensor had before ("new=old", setting lacrosseMap).
#define MAX_LACROSSE_MAP 16
#define BATTERY_CHANGE_WINDOW_MS 300000UL   // 5 minutes
struct LaCrosseMapEntry { byte From; byte To; };
LaCrosseMapEntry laCrosseMap[MAX_LACROSSE_MAP];
byte laCrosseMapCount = 0;
int batteryChangeId = -1;                  // sensor waiting for its new ID, -1 = none
unsigned long batteryChangeStart = 0;
bool ec3000OnlyKnownSetting = false;

#ifdef USE_MQTT_Pubsub
static void HandlePca301Command(const char *topic, const byte *payload, unsigned int length);

void callback(char* topic, byte* payload, unsigned int length) {
  HandlePca301Command(topic, payload, length);
  if (DebugHelper::enabled) {
  Serial.print(F("Message arrived ["));
  Serial.print(topic);
  Serial.print(F("] "));
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
  }
  // Switch on the LED if an 1 was received as first character
  if ((char)payload[0] == '1') {
    //digitalWrite(BUILTIN_LED, LOW);   // Turn the LED on (Note that LOW is the voltage level
    // but actually the LED is on; this is because
    // it is active low on the ESP-01)
  } else {
    //digitalWrite(BUILTIN_LED, HIGH);  // Turn the LED off by making the voltage HIGH
  }

}

static void ResetPca301Discovery();

void reconnectMqtt() {
  // Loop until we're reconnected
  if (DebugHelper::enabled) {
  Serial.print(F("MQTT disconnected - Attempting MQTT connection..."));
  }
  // Attempt to connect
  logger.println(String(F("Connecting to MQTT - user (eeprom setting): ")) + String(mqtt_user));
  String clientId = "LaCrosseGW_" + String(ESP.getChipId(), HEX);
  // last will: the broker sets <topic>/availability to "offline" when the gateway disappears
  String availabilityTopic = mqttTopicBaseGW + "/availability";
  if (client.connect(clientId.c_str(), mqtt_user, mqtt_password, availabilityTopic.c_str(), 0, true, "offline")) {
      Serial.println(F("connected"));
      client.publish(availabilityTopic.c_str(), "online", true);
      mqttConnects++;
      mqttStatusPending = true;
      // the broker may have lost the retained discovery messages: send them again
      gatewayDiscoveryPending = haDiscovery;
      if (ec3000Tracker != nullptr) ec3000Tracker->ResetDiscovery();
      ResetPca301Discovery();
      memset(laCrosseDiscovered, 0, sizeof(laCrosseDiscovered));
      memset(laCrosseDiscovered2, 0, sizeof(laCrosseDiscovered2));
      // Subscribe
      client.subscribe("esp32/output");
      // PCA301 switching: <topic>/PCA301/<ID>/set ON|OFF
      client.subscribe((mqttTopicBaseGW + F("/PCA301/+/set")).c_str());
  } else {
      Serial.print(F("failed, rc="));
      Serial.print(client.state());
      Serial.println(F(" try again later"));
  }
}
#endif

byte AddOnPinHandler(byte command, byte pin, byte value) {
  byte result = 1;
  if (sc16is750.IsConnected()) {
    switch (command) {
    case 1:
      sc16is750.PinMode(pin, value);
      break;
    case 2:
      sc16is750.DigitalWrite(pin, value);
      break;
    case 3:
      result = sc16is750.DigitalRead(pin);
      break;
    default:
      break;
    }
  }

  return result;
}

void SetDebugMode(boolean mode) {
  DEBUG = mode;
  SensorBase::SetDebugMode(mode);
  for (int i = 0; i < 5; i++) rfms[i]->SetDebugMode(mode);
}

void Dispatch(String data, String raw="", byte rfmNum=0) {
  if(USE_SERIAL) {
    String prefix = (rfmNum > 0) ? ("[RFM" + String(rfmNum) + "] ") : "";
    if (DebugHelper::enabled) Serial.println(prefix + data);
    else if (data.startsWith("OK ")) Serial.println(prefix + data);
  }
  
  if (USE_WIFI) {
    dataPort1.AddPayload(data);
    dataPort2.AddPayload(data);
    dataPort3.AddPayload(data);
  }

  if (raw.length() > 0) {
    raw = " [" + raw + "]";
  }

  if (data.startsWith("\n")) {
    data = data.substring(1);
  }
  logger.logData(data + raw);

  esp.Blink(1);
}

void SetDataRate(RFMxx *rfm, unsigned long dataRate) {
  if(rfm->GetDataRate() != 20000 && dataRate == 20000) {
    rfm->InitializeEC3000();
    rfm->EnableReceiver(true);
  }
  else if(rfm->GetDataRate() == 20000 && dataRate != 20000) {
    rfm->InitializeLaCrosse();
    rfm->EnableReceiver(true);
  }
  

  rfm->SetDataRate(dataRate);
}

static void HandleSerialPort(char c) {
  static unsigned long value;
  static bool rfmNumberFlag;
  static byte rfmNumber = 0;
  unsigned long dataRate = 0;
  static String commandString = "";
  static bool commandStringFlag = false;

  if(c != '"' && commandStringFlag) {
    commandString += c;
  }
  else if (c == '"') {
    if(!commandStringFlag) {
      commandStringFlag = true;
    }
    else {
      commandStringFlag = false;
      HandleCommandString(commandString);
      commandString = "";
    }
  }
  else if (c == ',') {
    commandData[commandDataPointer++] = value;
    value = 0;
  }
  else if(rfmNumberFlag) {
    rfmNumber = c - '0';
    rfmNumberFlag = false;
  }
  else if(c == '#') {
    rfmNumberFlag = true;
  }
  else if ('0' <= c && c <= '9') {
    value = 10 * value + c - '0';
  }
  else if (('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z')) {
    if (rfmNumber == 0) {
      rfmNumber = ('A' <= c && c <= 'Z') ? 2 : 1;
    }
  
    switch (c) {
    case 'a':
      // Activity LED    
      esp.EnableLED(value);
      break;

    case 'b':
      // Alarm 
      if (sc16is750.IsConnected()) {
        commandData[commandDataPointer] = value;
        if (++commandDataPointer == 2) {
          alarm.Set(commandData[0], commandData[1]);
        }
        else {
          alarm.Set(0, value);
        }
      }
      commandDataPointer = 0;
      break;

    case 'd':
      // DEBUG
      SetDebugMode(value);
      break;

    case 'e':
      if (value == 8266) {
        EEPROM.begin(EEPROM_SIZE);
        for (int i = 0; i < EEPROM_SIZE; i++) {
          EEPROM.write(i, 0);
        }
        EEPROM.commit();
        EEPROM.end();
        delay(500);
        ESP.restart();
        break;
      }
      else if (value == 8377) {
        ESP.restart();
      }
      break;
    
    case 'g':
      if (value == 1) {
        Settings *s = new Settings();
        s->Read(&logger);
        Dispatch(s->ToString());
        delete s;
      }
      break;
      
    case 'h':
      // height
      ownSensors.SetAltitudeAboveSeaLevel(value);
      break;
    case 'x':
    case 'X':
      // Tests
      HandleCommandX(value);
      break;
    case 'w':
      // wifi    
      if (!value) {
        StopWifi();
      }
      break;
    case 'r':
    case 'R':
      // Data rate
      switch (value) {
      case 0:
        dataRate = 17241ul;
        break;
      case 1:
        dataRate = 9579ul;
        break;
      case 2:
        dataRate = 8842ul;
        break;
      case 3:
        dataRate = 20000ul;
        break;
      default:
        dataRate = value;
        break;
      }
      if (rfmNumber == 1 && rfm1.IsConnected()) {
        DATA_RATE_R1 = dataRate;
        SetDataRate(&rfm1, DATA_RATE_R1);
      }
      else if (rfmNumber == 2 && rfm2.IsConnected()) {
        DATA_RATE_R2 = dataRate;
        SetDataRate(&rfm2, DATA_RATE_R2);
      }
      else if (rfmNumber == 3 && rfm3.IsConnected()) {
        DATA_RATE_R3 = dataRate;
        SetDataRate(&rfm3, DATA_RATE_R3);
      }
      else if (rfmNumber == 4 && rfm4.IsConnected()) {
        DATA_RATE_R4 = dataRate;
        SetDataRate(&rfm4, DATA_RATE_R4);
      }
      else if (rfmNumber == 5 && rfm5.IsConnected()) {
        DATA_RATE_R5 = dataRate;
        SetDataRate(&rfm5, DATA_RATE_R5);
      }

      break;
    case 'm':
    case 'M':
      if (rfmNumber == 1 && rfm1.IsConnected()) {
        rfm1.ToggleMode = value;
      }
      else if (rfmNumber == 2 && rfm2.IsConnected()) {
        rfm2.ToggleMode = value;
      }
      else if (rfmNumber == 3 && rfm3.IsConnected()) {
        rfm3.ToggleMode = value;
      }
      else if (rfmNumber == 4 && rfm4.IsConnected()) {
        rfm4.ToggleMode = value;
      }
      else if (rfmNumber == 5 && rfm5.IsConnected()) {
        rfm5.ToggleMode = value;
      }
      break;
    case 'o':
    case 'O':
      // Set HF parameter
      commandData[commandDataPointer] = value;
      HandleCommandO(rfmNumber, value, commandData, ++commandDataPointer);
      break;
    case 'p':
      PASS_PAYLOAD = value;
      break;
    case 's':
      // Send
      commandData[commandDataPointer] = value;
      HandlePCA301Send(commandData, ++commandDataPointer);
      commandDataPointer = 0;
      break;
    case 'S':
      // Send
      commandData[commandDataPointer] = value;
      HandleCommandS(commandData, ++commandDataPointer);
      commandDataPointer = 0;
      break;
    case 'i':
      // Init PCA301
      commandData[commandDataPointer] = value;
      HandleCommandI(commandData, ++commandDataPointer);
      commandDataPointer = 0;
      break;
    case 't':
    case 'T':
      // Toggle data rate
      if (rfmNumber == 1 && rfm1.IsConnected()) {
        rfm1.ToggleInterval = value;
      }
      else if (rfmNumber == 2 && rfm2.IsConnected()) {
        rfm2.ToggleInterval = value;
      }
      if (rfmNumber == 3 && rfm3.IsConnected()) {
        rfm3.ToggleInterval = value;
      }
      if (rfmNumber == 4 && rfm4.IsConnected()) {
        rfm4.ToggleInterval = value;
      }
      if (rfmNumber == 5 && rfm5.IsConnected()) {
        rfm5.ToggleInterval = value;
      }
      break;
    case 'v':
      // Version info
      HandleCommandV();
      break;

    case 'f':
    case 'F':
      if (rfmNumber == 1 && rfm1.IsConnected()) {
        rfm1.SetFrequency(value); 
      }
      else if (rfmNumber == 2 && rfm2.IsConnected()) {
        rfm2.SetFrequency(value);
      }
      else if (rfmNumber == 3 && rfm3.IsConnected()) {
        rfm3.SetFrequency(value);
      }
      else if (rfmNumber == 4 && rfm4.IsConnected()) {
        rfm4.SetFrequency(value);
      }
      else if (rfmNumber == 5 && rfm5.IsConnected()) {
        rfm5.SetFrequency(value);
      }
      break;

    case 'z':
      ANALYZE_FRAMES = (uint16_t)value;
      break;

    default:
      HandleCommandV();
      break;
    }
    value = 0;
    rfmNumberFlag = false;
    rfmNumber = 0;
  }
  else if (' ' < c && c < 'A') {
    HandleCommandV();
  }
  
}

void LoadRadioSettings(Settings &settings) {
  for (byte i = 0; i < 5; i++) {
    String p = "Radio" + String(i + 1);
    g_radio[i].type            = settings.Get(p + "Type", i == 0 ? "RFM69" : "---");
    g_radio[i].enabled         = (g_radio[i].type != "---");
    g_radio[i].freqKHz         = (long)settings.GetInt(p + "Freq", i == 0 ? 868310 : 868300);
    g_radio[i].fixedDataRate   = settings.Get(p + "DataRate", "17.241");
    g_radio[i].toggleMask      = (uint8_t) settings.GetInt(p + "ToggleMask",  0);
    g_radio[i].toggleIntervalS = (uint32_t)settings.GetInt(p + "ToggleInterval", i == 0 ? 30 : 0);
    g_radio[i].toggleIndex  = 0;
    g_radio[i].lastToggleMs = 0;
    String mode = settings.Get(p + "Mode", "lacrosse");
    g_radio[i].mode         = mode == "ec3000" ? 1 : mode == "pca301" ? 2 : 0;
    g_radio[i].pcaIntervalS = (word)settings.GetInt(p + "PcaInterval", 60);
    if (g_radio[i].mode != 0) {
      // fixed operating mode: no data rate toggling
      g_radio[i].toggleMask      = 0;
      g_radio[i].toggleIntervalS = 0;
      if (g_radio[i].mode == 1) g_radio[i].fixedDataRate = "20.000";
    }
  }
  // SS-Pins setzen (nur rfm1-3, rfm4+5 nutzen AddOn-Bus)
  const byte ssPinDefaults[3] = { RFM1_SS, RFM2_SS, RFM3_SS };
  RFMxx *rfmPtrs[3] = { &rfm1, &rfm2, &rfm3 };
  for (byte i = 0; i < 3; i++) {
    String key = "Radio" + String(i + 1) + "SS";
    int pin = settings.GetInt(key, ssPinDefaults[i]);
    rfmPtrs[i]->SetSS((byte)pin);
  }
}

void HandleCommandString(String command) {
  String upperCommand = command;
  upperCommand.toUpperCase();

  if (upperCommand.startsWith("OLED ") && display.IsConnected()) {
    display.Command(command.substring(5));
  }
  else if (upperCommand.startsWith("MCP ") && digitalPorts.IsConnected()) {
    digitalPorts.Command(command.substring(4));
  }
  else if (upperCommand.startsWith("SETUP ")) {
    Settings *settings = new Settings();
    settings->Read(&logger);

    DebugHelper::setEnabled(settings->GetBool("debug"));
    DebugHelper::begin();

    bool radioLock = settings->GetBool("RadioLock", false);
    String savedRadio[5][5];
    const char* radioKeys[] = {"Type", "Freq", "DataRate", "ToggleMask", "ToggleInterval"};
    if (radioLock) {
      for (byte i = 0; i < 5; i++) {
        String p = "Radio" + String(i + 1);
        for (byte k = 0; k < 5; k++) {
          savedRadio[i][k] = settings->Get(p + radioKeys[k], "");
        }
      }
    }

    settings->FromString(command.substring(6));

    if (radioLock) {
      for (byte i = 0; i < 5; i++) {
        String p = "Radio" + String(i + 1);
        for (byte k = 0; k < 5; k++) {
          if (savedRadio[i][k].length() > 0) {
            settings->Add(p + radioKeys[k], savedRadio[i][k]);
          }
        }
      }
    }

    settings->Write();
    delete settings;
  }
  else if (upperCommand.startsWith("WATCHDOG ")) {
    watchdog.Command(command.substring(9));
  }
  else if (upperCommand.startsWith("FIRMWARE")) {
    serialPortFlasher.Begin();
  }
}

void HandleCommandI(unsigned long *commandData, byte length){
  word interval = 60;
  if (length == 3) {
    interval = commandData[2];
  }

  if (length >= 2) {
    RFMxx *rfm;
    switch (commandData[0]) {
    case 1:
      rfm = &rfm1;
      break;
    case 2:
      rfm = &rfm2;
      break;
    case 3:
      rfm = &rfm3;
      break;
    case 4:
      rfm = &rfm4;
      break;
    case 5:
      rfm = &rfm5;
      break;
    default:
      rfm = NULL;
      break;
    }
    if (rfm != NULL){
      if (pca301 == nullptr) {
        pca301 = new PCA301();
        pca301->EnableLogging(pca301Logging);
        pca301->SetLogItemCallback([](String logItem) {
          logger.println(String(F("PCA301: ")) + logItem);
        });
      }
      pca301->Begin(rfm, commandData[1], interval, [](String key, String value, bool write) {
        String result = "";
        Settings *s = new Settings();
        if (write) {
          s->Read(&logger);
          s->Add(key, value);
          s->Write();
        } else {
          s->Read(&logger);
          result = s->Get(key, value);
        }
        delete s;
        return result;
      });
    }
  }
  
}

// This function is for testing 
void HandleCommandX(byte value) {
  if (value == 22) {
    String dhtTest = dht.TryInitialize(0) ? F("OK :-)") : F("not found :-(");
    logger.println(String(F("DHT22: ")) + dhtTest);
  }
}

void HandleCommandS(unsigned long *data, byte size) {
  rfm1.EnableReceiver(false);

  struct CustomSensor::Frame frame;
  frame.ID = data[0];
  frame.NbrOfDataBytes = size - 1;

  for (int i = 0; i < frame.NbrOfDataBytes; i++) {
    frame.Data[i] = data[i + 1];
  }

  CustomSensor::SendFrame(&frame, &rfm1, DATA_RATE_S1);

  rfm1.EnableReceiver(true);
}

void HandlePCA301Send(unsigned long *data, byte size) {
  if (size == 10 && Pca301Active()) {
    pca301->GetUsedRadio()->EnableReceiver(false);

    byte payload[10];
    for (int i = 0; i < 10; i++) {
      payload[i] = data[i];
    }
    pca301->SendPayload(payload, false);

    pca301->GetUsedRadio()->EnableReceiver(true);

  }
}

RFMxx *GetRfmForNumber(byte number) {
  if (number >= 1 && number <= 5) return rfms[number - 1];
  return NULL;
}

void HandleCommandO(byte rfmNbr, unsigned long value, unsigned long *data, byte size) {
  // 1,4o for RFM69
  RFMxx *rfm = GetRfmForNumber(rfmNbr);
  if (size == 2 && rfm->GetRadioType() == RFMxx::RFM69CW) {
    rfm->SetHFParameter(data[0], data[1]);
  }
}

static void AppendRfmInfo(String &result, byte num, RFMxx *rfm) {
  if (!rfm->IsConnected()) return;
  result += (num == 1) ? F(" (") : F(" + (");
  result += String(num);
  result += "=";
  result += rfm->GetRadioName();
  result += F(" f:");
  result += rfm->GetFrequency();
  if (rfm->ToggleInterval) {
    result += F(" t:");
    result += rfm->ToggleInterval;
    result += "~";
    result += rfm->ToggleMode;
  } else if (rfm->GetRadioType() == RFMxx::RadioType::RFM95W) {
    result += F(" LoRa SF=");
    result += String(rfm->GetSpreadingFactor());
    result += F(" BW=");
    result += String(rfm->GetBandwidthHz() / 1000);
    result += F(" kHz");
  } else {
    result += F(" r:");
    result += rfm->GetDataRate();
  }
  result += ")";
}

void HandleCommandV() {
  String result = "\n";

  result += "[";
  result += PROGNAME;
  result += ".";
  result += PROGVERS;

  for (int i = 0; i < 5; i++) AppendRfmInfo(result, i + 1, rfms[i]);

  if (ownSensors.HasSHT75()) {
    result += F(" + SHT75");
  }
  if (ownSensors.HasBMP180()) {
    result += F(" + BMP180");
  }
  if (ownSensors.HasBMP280()) {
    result += F(" + BMP280");
  }
  if (ownSensors.HasBME280()) {
    result += F(" + BME280");
  }
  if (ownSensors.HasBME680()) {
    result += F(" + BME680");
  }
  if (ownSensors.HasDHT22()) {
    result += F(" + DHT22");
  }
  if (ownSensors.HasLM75()) {
    result += F(" + LM75");
  }
  if(ownSensors.HasBH1750()) {
    result += F(" + BH1750");
  }
  if (sc16is750.IsConnected() || sc16is750_2.IsConnected()) {
    result += F(" + SC16IS750 (");
    if (sc16is750.IsConnected()) {
      result += F("0x90");
    }
    if (sc16is750.IsConnected() && sc16is750_2.IsConnected()) {
      result += F(", ");
    }
    if (sc16is750_2.IsConnected()) {
      result += F("0x92");
    }
    result += ")";
  }
  if (display.IsConnected()) {
    result += F(" + OLED");
  }
  if (digitalPorts.IsConnected()) {
    result += F(" + MCP23008");
  }

  result += F(" {IP=");
  if (WiFi.status() == WL_CONNECTED) {
    result += WiFi.localIP().toString();
  }
  else if (!USE_WIFI) {
    result += F("Disabled");
  }
  else {
    result += WiFi.softAPIP().toString();
  }
  result += "}";

  result += "]";
  
  Dispatch(result);
}

#define MAX_LACROSSE_SENSORS 64    
#define ACTIVE_CH_LEN (MAX_LACROSSE_SENSORS/8)
char activeChannel[ACTIVE_CH_LEN] = {0};
char activeChannelStr[2 + 2 * ACTIVE_CH_LEN + 1]; //leading '0x' - ...data... - tailing \0 byte
char *activeChannelStrPtr;
unsigned long sensorRxTime[MAX_LACROSSE_SENSORS] = {0};
unsigned long sensorRxTime2[MAX_LACROSSE_SENSORS] = {0};   // second channel of 2-channel sensors

//MQTT data buffer
char bufData[30];
char bufTopic[160];

// Ermittelt RFM-Nummer (1-5) aus SS-Pin, 0 = unbekannt
static byte GetRfmNumber(RFMxx *rfm) {
  for (byte i = 0; i < 5; i++) {
    if (rfms[i] == rfm) return i + 1;
  }
  return 0;
}

// Last values of the LaCrosse sensors for /api/data and the live page
struct LaCrosseEntry {
  bool Used;
  byte ID;
  float Temperature;
  byte Humidity;
  bool NewBattery;
  bool WeakBattery;
  int RSSI;
  unsigned long LastSeen;
  byte RawID;                              // ID from the radio, differs from ID after a battery change
  unsigned long FirstSeen;
  // second channel of a 2-channel sensor (TX25-IT: frames with humidity 125 under the same ID)
  bool HasChannel1;                        // Temperature/Humidity hold a frame of the first channel
  bool HasChannel2;
  float Temperature2;
  unsigned long LastSeen2;
};
#define MAX_LACROSSE_ENTRIES 16
#define LACROSSE_HUMIDITY_CHANNEL2 125
LaCrosseEntry laCrosseEntries[MAX_LACROSSE_ENTRIES] = {};

// Name of a LaCrosse ID from the setting lacrosseNames ("1A=Wohnzimmer, 2B=Keller"), empty if none
static String LaCrosseName(byte id) {
  const String &names = lacrosseNamesSetting;
  int start = 0;
  while (start < (int)names.length()) {
    int end = EC3000Tracker::NextNameSeparator(names, start);
    int eq = names.indexOf('=', start);
    if (eq > start && eq < end) {
      String idStr = names.substring(start, eq);
      idStr.trim();
      char *rest;
      unsigned long entryId = strtoul(idStr.c_str(), &rest, 16);
      if (idStr.length() > 0 && idStr.length() <= 2 && *rest == '\0' && entryId == id) {
        return EC3000Tracker::CleanName(names.substring(eq + 1, end));
      }
    }
    start = end + 1;
  }
  return String();
}

static String HexId(byte id) {
  char buf[3];
  snprintf(buf, sizeof(buf), "%02X", id);
  return String(buf);
}

// Topic part of a LaCrosse sensor: the hex ID, or with lacrosseNameTopics its name (characters MQTT
// does not allow in a topic level, and spaces, become '_')
static String LaCrosseTopicId(byte id) {
  if (lacrosseNameTopics) {
    String name = LaCrosseName(id);
    if (name.length() > 0) {
      for (unsigned int i = 0; i < name.length(); i++) {
        char c = name[i];
        if (c == '/' || c == '+' || c == '#' || c == ' ') {
          name[i] = '_';
        }
      }
      return name;
    }
  }
  return HexId(id);
}

// lacrosseMap = "3C=1A, 4F=2B" (ID from the radio = ID used by the gateway)
static void LoadLaCrosseMap(const String &setting) {
  laCrosseMapCount = 0;
  int start = 0;
  while (start < (int)setting.length() && laCrosseMapCount < MAX_LACROSSE_MAP) {
    int end = EC3000Tracker::NextNameSeparator(setting, start);
    int eq = setting.indexOf('=', start);
    if (eq > start && eq < end) {
      String from = setting.substring(start, eq);
      String to = setting.substring(eq + 1, end);
      from.trim();
      to.trim();
      char *r1;
      char *r2;
      unsigned long f = strtoul(from.c_str(), &r1, 16);
      unsigned long t = strtoul(to.c_str(), &r2, 16);
      if (from.length() > 0 && to.length() > 0 && *r1 == '\0' && *r2 == '\0' && f < 64 && t < 64 && f != t) {
        laCrosseMap[laCrosseMapCount].From = f;
        laCrosseMap[laCrosseMapCount].To = t;
        laCrosseMapCount++;
      }
    }
    start = end + 1;
  }
}

static String LaCrosseMapString() {
  String result;
  for (byte i = 0; i < laCrosseMapCount; i++) {
    if (i > 0) {
      result += F(", ");
    }
    result += HexId(laCrosseMap[i].From) + "=" + HexId(laCrosseMap[i].To);
  }
  return result;
}

static void SaveLaCrosseMap() {
  Settings *s = new Settings();
  s->Read(&logger);
  s->Add("lacrosseMap", LaCrosseMapString());
  s->Write();
  delete s;
}

// Can rawId be the new ID of the sensor waiting for its battery change? Not mapped yet and either
// never seen or first seen at most 5 minutes before the button was pressed (batteries changed first).
// Returns the table entry of rawId (to remove it) or nullptr; sets ok.
static LaCrosseEntry *CheckNewLaCrosseId(byte rawId, bool &ok) {
  ok = false;
  for (byte i = 0; i < laCrosseMapCount; i++) {
    if (laCrosseMap[i].From == rawId || laCrosseMap[i].To == rawId) return nullptr;
  }
  for (byte i = 0; i < MAX_LACROSSE_ENTRIES; i++) {
    LaCrosseEntry *e = &laCrosseEntries[i];
    if (e->Used && (e->ID == rawId || e->RawID == rawId)) {
      ok = e->ID == rawId && e->RawID == rawId && (long)(e->FirstSeen - (batteryChangeStart - BATTERY_CHANGE_WINDOW_MS)) >= 0;
      return e;
    }
  }
  ok = true;
  return nullptr;
}

// Called for every valid LaCrosse frame before it is recorded and published: completes a pending
// battery change and replaces the radio ID by the mapped ID. FHEM (OK 9 ...) still gets the radio ID.
static void ApplyLaCrosseMap(LaCrosse::Frame &frame) {
  if (batteryChangeId >= 0 && millis() - batteryChangeStart > BATTERY_CHANGE_WINDOW_MS) {
    logger.println(String(F("Battery change for LaCrosse ")) + HexId(batteryChangeId) + F(": no new ID within 5 minutes"));
    batteryChangeId = -1;
  }
  byte rawId = frame.ID;
  // a new ID: not seen yet, not mapped yet and the sensor reports new batteries
  bool isNew = false;
  LaCrosseEntry *rawEntry = nullptr;
  if (batteryChangeId >= 0 && rawId != batteryChangeId && rawId < 64 && frame.NewBatteryFlag) {
    rawEntry = CheckNewLaCrosseId(rawId, isNew);
  }
  if (isNew) {
    if (rawEntry != nullptr) {
      rawEntry->Used = false;   // the new ID was shown on its own before the button was pressed
    }
    byte keep = 0;
    for (byte i = 0; i < laCrosseMapCount; i++) {
      // drop the old mapping of this sensor and any old use of the new radio ID
      if (laCrosseMap[i].To != batteryChangeId && laCrosseMap[i].From != rawId) {
        laCrosseMap[keep++] = laCrosseMap[i];
      }
    }
    laCrosseMapCount = keep;
    if (laCrosseMapCount < MAX_LACROSSE_MAP) {
      laCrosseMap[laCrosseMapCount].From = rawId;
      laCrosseMap[laCrosseMapCount].To = batteryChangeId;
      laCrosseMapCount++;
      SaveLaCrosseMap();
      logger.println(String(F("Battery change: LaCrosse ")) + HexId(rawId) + F(" is now ") + HexId(batteryChangeId));
    }
    batteryChangeId = -1;
  }
  for (byte i = 0; i < laCrosseMapCount; i++) {
    if (laCrosseMap[i].From == rawId) {
      frame.ID = laCrosseMap[i].To;
      break;
    }
  }
}

// POST /api/lacrosse/battery?id=1A starts a battery change for sensor 1A, without id it cancels
static void HandleBatteryChange(ESP8266WebServer *server) {
  String id = server->arg("id");
  id.trim();
  char *rest;
  unsigned long value = strtoul(id.c_str(), &rest, 16);
  if (id.length() > 0 && *rest == '\0' && value < 64) {
    batteryChangeId = value;
    batteryChangeStart = millis();
    logger.println(String(F("Battery change for LaCrosse ")) + HexId(value) + F(" started, waiting 5 minutes for a new ID"));
  } else {
    batteryChangeId = -1;
  }
  server->send(200, "application/json", batteryChangeId >= 0 ? F("{\"ok\":true}") : F("{\"ok\":false}"));
}

// G4: name list ("1A=Wohnzimmer, 2B=Keller") with the entry of id replaced, removed when name is empty
static String ReplaceName(const String &names, unsigned long id, const String &idText, const String &name) {
  String result;
  int start = 0;
  while (start < (int)names.length()) {
    int end = EC3000Tracker::NextNameSeparator(names, start);
    String entry = names.substring(start, end);
    start = end + 1;
    entry.trim();
    if (entry.length() == 0) continue;
    int eq = entry.indexOf('=');
    String idStr = eq < 0 ? entry : entry.substring(0, eq);
    idStr.trim();
    char *rest;
    unsigned long entryId = strtoul(idStr.c_str(), &rest, 16);
    if (idStr.length() > 0 && *rest == '\0' && entryId == id) continue;
    if (result.length() > 0) result += F(", ");
    result += entry;
  }
  if (name.length() > 0) {
    if (result.length() > 0) result += F(", ");
    result += idText + "=" + name;
  }
  return result;
}

// POST /api/name?type=lacrosse|ec3000&id=1A&name=Wohnzimmer: rename from the Live page, without a restart
static void HandleNameChange(ESP8266WebServer *server) {
  String type = server->arg("type");
  String id = server->arg("id");
  id.trim();
  id.toUpperCase();
  String name = EC3000Tracker::CleanName(server->arg("name"));
  if (name.length() > 30) name = name.substring(0, 30);
  bool isLaCrosse = type == "lacrosse";
  char *rest;
  unsigned long value = strtoul(id.c_str(), &rest, 16);
  bool ok = id.length() > 0 && *rest == '\0' &&
            (isLaCrosse ? value < 64 : (type == "ec3000" && value > 0 && value <= 0xFFFF));
  if (ok) {
    Settings *s = new Settings();
    s->Read(&logger);
    if (isLaCrosse) {
      lacrosseNamesSetting = ReplaceName(lacrosseNamesSetting, value, id, name);
      s->Add("lacrosseNames", lacrosseNamesSetting);
      laCrosseDiscovered[value / 32] &= ~(1UL << (value % 32));   // Home Assistant gets the new name with the next frame
    } else {
      String names = ReplaceName(s->Get("ec3000Names", ""), value, id, name);
      s->Add("ec3000Names", names);
      if (ec3000Tracker != nullptr) {
        ec3000Tracker->SetNames(names, ec3000OnlyKnownSetting);
        ec3000Tracker->ResetDiscovery();
      } else {
        ec3000NamesSetting = names;
      }
    }
    s->Write();
    delete s;
    logger.println(String(F("Name of ")) + type + " " + id + F(" set to '") + name + "'");
  }
  server->send(200, "application/json", ok ? F("{\"ok\":true}") : F("{\"ok\":false}"));
}

// -- Plausibility of LaCrosse frames ------------------------------------------------
// The CRC-8 of a LaCrosse frame lets about 1 of 4096 noise frames through (header 9 and CRC by chance).
// With a weak signal the radio receives noise all the time, so after some hours "sensors" with random
// ID and values appear. A frame is only accepted when it fits the sensor's last accepted values or when
// a second frame of the same radio ID with nearly the same values arrives within 3 minutes.
// A real sensor sends every 4-10 s, so a new sensor is shown after its second frame.
#define LACROSSE_CANDIDATES 8
#define LACROSSE_CONFIRM_MS 180000UL      // second frame within 3 minutes
#define LACROSSE_KNOWN_MS 900000UL        // last accepted frame not older than 15 minutes
struct LaCrosseCandidate {
  byte Key;                               // radio ID + 64 for the second channel (humidity 125), 0xFF = free
  int16_t Temp10;
  byte Humidity;
  unsigned long Time;
};
LaCrosseCandidate laCrosseCandidates[LACROSSE_CANDIDATES];
bool laCrosseCandidatesReady = false;
unsigned long laCrosseRejected = 0;       // frames dropped by the plausibility check since the start

static bool LaCrosseHumidityFits(byte a, byte b, byte maxDiff) {
  bool aValue = a <= 99, bValue = b <= 99;
  if (aValue != bValue) return false;
  if (!aValue) return a == b;
  return (a > b ? a - b : b - a) <= maxDiff;
}

// true: frame can be shown and published. false: kept as candidate and dropped for now.
static bool ConfirmLaCrosseFrame(const LaCrosse::Frame &frame) {
  if (!laCrosseCandidatesReady) {
    for (byte i = 0; i < LACROSSE_CANDIDATES; i++) laCrosseCandidates[i].Key = 0xFF;
    laCrosseCandidatesReady = true;
  }
  byte rawId = frame.ID;
  bool secondChannel = frame.Humidity == LACROSSE_HUMIDITY_CHANNEL2;
  byte key = rawId + (secondChannel ? 64 : 0);
  int16_t temp10 = (int16_t)lroundf(frame.Temperature * 10);
  unsigned long now = millis();

  // 1. sensor already shown: the values must fit its last accepted frame
  for (byte i = 0; i < MAX_LACROSSE_ENTRIES; i++) {
    LaCrosseEntry *e = &laCrosseEntries[i];
    if (!e->Used || e->RawID != rawId) continue;
    if (secondChannel) {
      if (e->HasChannel2 && now - e->LastSeen2 < LACROSSE_KNOWN_MS) {
        if (fabsf(frame.Temperature - e->Temperature2) <= 3.0f) return true;
        break;   // a jump: accepted only if the next frame confirms it
      }
    } else if (e->HasChannel1 && now - e->LastSeen < LACROSSE_KNOWN_MS) {
      if (fabsf(frame.Temperature - e->Temperature) <= 3.0f && LaCrosseHumidityFits(frame.Humidity, e->Humidity, 10)) {
        return true;
      }
      break;   // a jump: accepted only if the next frame confirms it
    }
  }

  // 2. a candidate with nearly the same values confirms the frame
  LaCrosseCandidate *slot = nullptr;
  for (byte i = 0; i < LACROSSE_CANDIDATES; i++) {
    LaCrosseCandidate *c = &laCrosseCandidates[i];
    if (c->Key != key) continue;
    if (now - c->Time <= LACROSSE_CONFIRM_MS && abs(temp10 - c->Temp10) <= 10 && LaCrosseHumidityFits(frame.Humidity, c->Humidity, 5)) {
      c->Key = 0xFF;
      return true;
    }
    slot = c;
    break;
  }

  // 3. remember the frame (free slot, else the oldest) and drop it for now
  for (byte i = 0; i < LACROSSE_CANDIDATES && slot == nullptr; i++) {
    if (laCrosseCandidates[i].Key == 0xFF) slot = &laCrosseCandidates[i];
  }
  if (slot == nullptr) {
    slot = &laCrosseCandidates[0];
    for (byte i = 1; i < LACROSSE_CANDIDATES; i++) {
      if (now - laCrosseCandidates[i].Time > now - slot->Time) slot = &laCrosseCandidates[i];
    }
  }
  slot->Key = key;
  slot->Temp10 = temp10;
  slot->Humidity = frame.Humidity;
  slot->Time = now;
  laCrosseRejected++;
  return false;
}

static void RecordLaCrosse(const LaCrosse::Frame &frame, byte rawId, int rssi) {
  // same ID, else a free slot, else the sensor not seen for the longest time
  LaCrosseEntry *slot = nullptr;
  for (byte i = 0; i < MAX_LACROSSE_ENTRIES && slot == nullptr; i++) {
    if (laCrosseEntries[i].Used && laCrosseEntries[i].ID == frame.ID) slot = &laCrosseEntries[i];
  }
  for (byte i = 0; i < MAX_LACROSSE_ENTRIES && slot == nullptr; i++) {
    if (!laCrosseEntries[i].Used) slot = &laCrosseEntries[i];
  }
  if (slot == nullptr) {
    slot = &laCrosseEntries[0];
    for (byte i = 1; i < MAX_LACROSSE_ENTRIES; i++) {
      if (millis() - laCrosseEntries[i].LastSeen > millis() - slot->LastSeen) slot = &laCrosseEntries[i];
    }
  }
  if (!slot->Used || slot->ID != frame.ID) {
    slot->FirstSeen = millis();
    slot->HasChannel1 = false;
    slot->HasChannel2 = false;
    slot->Temperature = 0;
    slot->Humidity = 0;
  }
  slot->Used = true;
  slot->ID = frame.ID;
  if (frame.Humidity == LACROSSE_HUMIDITY_CHANNEL2) {
    // second channel: own temperature, the values of the first channel stay
    slot->HasChannel2 = true;
    slot->Temperature2 = frame.Temperature;
    slot->LastSeen2 = millis();
  } else {
    slot->HasChannel1 = true;
    slot->Temperature = frame.Temperature;
    slot->Humidity = frame.Humidity;
  }
  slot->NewBattery = frame.NewBatteryFlag;
  slot->WeakBattery = frame.WeakBatteryFlag;
  slot->RSSI = rssi;
  slot->LastSeen = millis();
  slot->RawID = rawId;
}

#ifdef USE_MQTT_Pubsub
static void PublishLaCrosseDiscovery(const LaCrosse::Frame &frame);

static void PublishValue(const String &topic, const String &value) {
  topic.toCharArray(bufTopic, sizeof(bufTopic));
  value.toCharArray(bufData, sizeof(bufData));
  client.publish(bufTopic, bufData);
}

// Publishes a LaCrosse frame (TX29DTH etc.) to MQTT.
// Runs for every received frame, independent of the analyze mode (<n>z).
// Topics and payloads are the same as before:
//   <topic>/<ID>/newBat, /temp, /hum, /weakBat, /timeStamp, <topic>/lacrosse_ids, <topic>/lacrosse_newid
// Second channel of a 2-channel sensor (TX25-IT, humidity 125): <topic>/<ID>/temp2 (+ newBat, weakBat,
// timeStamp), with its own publish interval; temp and hum are not overwritten by it.
static void PublishLaCrosseMqtt(const LaCrosse::Frame &frame) {
  if (!mqttEnabled) {
    return;
  }

  if (WiFi.status() != WL_CONNECTED) {
    logger.println(F("WiFi disconnected - skip MQTT publish"));
    return;
  }

  unsigned long timeNow = millis();
  unsigned int sensorId = frame.ID;
  if (sensorId >= MAX_LACROSSE_SENSORS) {
    logger.print(F("Error - Too big sensor ID received: "));
    logger.println(sensorId);
    // limit sensor ID to avoid memory overwrites!
    sensorId = MAX_LACROSSE_SENSORS - 1;
  }

  // publish if the sensor (channel) was not published within the interval or is received for the first time
  bool secondChannel = frame.Humidity == LACROSSE_HUMIDITY_CHANNEL2;
  unsigned long *rxTime = secondChannel ? &sensorRxTime2[sensorId] : &sensorRxTime[sensorId];
  bool publishData = false;
  if (client.connected() && ((timeNow - *rxTime) > (secBetweenPublish * 1000) || *rxTime == 0)) {
    publishData = true;
    *rxTime = timeNow;
  }
  else if (!client.connected()) {
    logger.println(F("MQTT unconnected - skip to publish!"));
  }

  // remember the sensor in the bit field of active IDs
  activeChannel[(sensorId / 8) & 0x0F] |= (1 << (sensorId % 8));
  char activeChannelStrNew[2 + 2 * ACTIVE_CH_LEN + 1]; // leading '0x' - ...data... - tailing \0 byte
  activeChannelStrNew[0] = '0';
  activeChannelStrNew[1] = 'x';
  activeChannelStrPtr = &activeChannelStrNew[2];
  for (int i = 0; i < ACTIVE_CH_LEN; i++) {
    activeChannelStrPtr += sprintf(activeChannelStrPtr, "%02X", activeChannel[ACTIVE_CH_LEN - i - 1]);
  }
  bool newId = strcmp(activeChannelStrNew, activeChannelStr) != 0;
  strcpy(activeChannelStr, activeChannelStrNew);

  if (!publishData) {
    return;
  }

  uint32_t *discovered = secondChannel ? laCrosseDiscovered2 : laCrosseDiscovered;
  if (haDiscovery && !(discovered[sensorId / 32] & (1UL << (sensorId % 32)))) {
    PublishLaCrosseDiscovery(frame);
    discovered[sensorId / 32] |= 1UL << (sensorId % 32);
  }

  String id = String(frame.ID, HEX);
  if (id.length() == 1) {
    id = '0' + id;
  }
  id.toUpperCase();
  String timeNowLocal = getLocalTimeString();
  logger.println(String(F("Publishing LaCrosse ")) + id + F(" (") + timeNowLocal + F(")"));

  if (newId) {
    PublishValue(mqttTopicBaseGW + "/lacrosse_newid", id);
  }
  PublishValue(mqttTopicBaseGW + "/lacrosse_ids", activeChannelStr);

  String topicBase = mqttTopicBaseGW + "/" + LaCrosseTopicId(frame.ID);
  PublishValue(topicBase + "/newBat", String(frame.NewBatteryFlag, DEC));
  if (secondChannel) {
    PublishValue(topicBase + "/temp2", String(frame.Temperature));
  } else {
    PublishValue(topicBase + "/temp", String(frame.Temperature));
    PublishValue(topicBase + "/hum", String(frame.Humidity));
  }
  PublishValue(topicBase + "/weakBat", String(frame.WeakBatteryFlag, DEC));
  PublishValue(topicBase + "/timeStamp", timeNowLocal);
}
#endif

static String EC3000IdString(word id) {
  char buf[5];
  snprintf(buf, sizeof(buf), "%04X", id);
  return String(buf);
}

#ifdef USE_MQTT_Pubsub
// Publishes one EC3000 energy monitor as JSON to <topic>/EC3000/<ID>
static void PublishEC3000Mqtt(EC3000Tracker::Device *device) {
  const EC3000::Frame &f = device->Last;
  char json[220];
  snprintf_P(json, sizeof(json),
    PSTR("{\"power\":%.1f,\"energy\":%.3f,\"max_power\":%.1f,\"total_seconds\":%lu,\"on_seconds\":%lu,"
    "\"resets\":%u,\"state\":\"%s\",\"rssi\":%d,\"rfm\":%u}"),
    f.Power, f.Consumption, f.MaximumPower, (unsigned long)f.TotalSeconds, (unsigned long)f.OnSeconds,
    (unsigned int)f.NumberOfResets, f.IsOn ? "ON" : "OFF", device->RSSI, (unsigned int)device->Rfm);
  String topic = mqttTopicBaseGW + "/EC3000/" + EC3000IdString(f.ID);
  if (PublishStream(topic, json, false)) {
    ec3000Tracker->SetPublished(device);
  }
}
#endif

#ifdef USE_MQTT_Pubsub
// Publishes without the PubSubClient buffer (default 256 bytes): the payload is streamed,
// so the buffer does not have to be enlarged and no heap is kept for it
static bool PublishStream(const String &topic, const char *payload, bool retained) {
  size_t length = strlen(payload);
  if (!client.beginPublish(topic.c_str(), length, retained)) {
    return false;
  }
  client.write((const uint8_t *)payload, length);
  return client.endPublish();
}

static String GatewayDeviceId() {
  return "lgw_" + String(ESP.getChipId(), HEX);
}

// One Home Assistant entity of an EC3000 device
static void PublishEC3000DiscoveryEntity(word id, const char *component, const char *key, const char *name,
                                         const char *valueTemplate, const __FlashStringHelper *extraFlash) {
  String extra(extraFlash);
  char json[MQTT_JSON_SIZE];
  const size_t jsonSize = sizeof(json);
  String idStr = EC3000IdString(id);
  String stateTopic = mqttTopicBaseGW + "/EC3000/" + idStr;
  unsigned long expireAfter = secBetweenPublish * 3 > 300 ? secBetweenPublish * 3 : 300;
  String deviceName = ec3000Tracker->GetName(id);
  if (deviceName.length() == 0) {
    deviceName = "EC3000 " + idStr;
  }
  snprintf_P(json, jsonSize,
    PSTR("{\"name\":\"%s\",\"unique_id\":\"lgw_ec3000_%s_%s\",\"state_topic\":\"%s\","
    "\"value_template\":\"{{ value_json.%s }}\",\"expire_after\":%lu,\"availability_topic\":\"%s/availability\",%s"
    "\"device\":{\"identifiers\":[\"lgw_ec3000_%s\"],\"name\":\"%s\","
    "\"manufacturer\":\"Conrad\",\"model\":\"Energy Count 3000\",\"via_device\":\"%s\"}}"),
    name, idStr.c_str(), key, stateTopic.c_str(), valueTemplate, expireAfter, mqttTopicBaseGW.c_str(), extra.c_str(),
    idStr.c_str(), deviceName.c_str(), GatewayDeviceId().c_str());
  String topic = String(HA_DISCOVERY_PREFIX) + "/" + component + "/lgw_ec3000_" + idStr + "/" + key + "/config";
  PublishStream(topic, json, true);
}

// One Home Assistant diagnostic entity of the gateway itself, state from <topic>/status
static void PublishGatewayDiscoveryEntity(const char *key, const char *name, const __FlashStringHelper *extraFlash) {
  char json[MQTT_JSON_SIZE];
  const size_t jsonSize = sizeof(json);
  String extra(extraFlash);
  String id = GatewayDeviceId();
  snprintf_P(json, jsonSize,
    PSTR("{\"name\":\"%s\",\"unique_id\":\"%s_%s\",\"state_topic\":\"%s/status\","
    "\"value_template\":\"{{ value_json.%s }}\",\"availability_topic\":\"%s/availability\","
    "\"entity_category\":\"diagnostic\",%s"
    "\"device\":{\"identifiers\":[\"%s\"],\"name\":\"%s\",\"manufacturer\":\"FHEM / HCS\","
    "\"model\":\"LaCrosseGateway MQTT\",\"sw_version\":\"%s\",\"configuration_url\":\"http://%s/\"}}"),
    name, id.c_str(), key, mqttTopicBaseGW.c_str(), key, mqttTopicBaseGW.c_str(), extra.c_str(),
    id.c_str(), gatewayName.c_str(), PROGVERS, WiFi.localIP().toString().c_str());
  String topic = String(HA_DISCOVERY_PREFIX) + "/sensor/" + id + "/" + key + "/config";
  PublishStream(topic, json, true);
}

static void PublishGatewayDiscovery() {
  PublishGatewayDiscoveryEntity("uptime", "Uptime",
    F("\"unit_of_measurement\":\"s\",\"device_class\":\"duration\",\"state_class\":\"total_increasing\","));
  PublishGatewayDiscoveryEntity("wifi_rssi", "WiFi RSSI",
    F("\"unit_of_measurement\":\"dBm\",\"device_class\":\"signal_strength\",\"state_class\":\"measurement\","));
  PublishGatewayDiscoveryEntity("free_heap", "Free heap",
    F("\"unit_of_measurement\":\"B\",\"device_class\":\"data_size\",\"state_class\":\"measurement\","));
  PublishGatewayDiscoveryEntity("mqtt_reconnects", "MQTT reconnects", F("\"state_class\":\"total_increasing\","));
  PublishGatewayDiscoveryEntity("frames_per_minute", "Frames per minute",
    F("\"unit_of_measurement\":\"1/min\",\"state_class\":\"measurement\","));
  PublishGatewayDiscoveryEntity("reset_reason", "Reset reason", F(""));
  PublishGatewayDiscoveryEntity("ip", "IP address", F(""));
  gatewayDiscoveryPending = false;
}

// <topic>/status every 5 minutes and after every MQTT connect
static void PublishGatewayStatus() {
  byte ec3000Devices = 0;
  for (byte i = 0; ec3000Tracker != nullptr && i < ec3000Tracker->GetCapacity(); i++) {
    if (ec3000Tracker->GetAt(i)->Used && ec3000Tracker->GetAt(i)->Confirmed) ec3000Devices++;
  }
  char json[320];
  snprintf_P(json, sizeof(json),
    PSTR("{\"version\":\"%s\",\"uptime\":%lu,\"wifi_rssi\":%d,\"ip\":\"%s\",\"free_heap\":%u,"
    "\"max_free_block\":%u,\"mqtt_reconnects\":%u,\"reset_reason\":\"%s\",\"frames_per_minute\":%u,"
    "\"ec3000_devices\":%u}"),
    PROGVERS, millis() / 1000, WiFi.RSSI(), WiFi.localIP().toString().c_str(), ESP.getFreeHeap(),
    ESP.getMaxFreeBlockSize(), mqttConnects > 0 ? mqttConnects - 1 : 0, ESP.getResetReason().c_str(),
    (unsigned int)stateManager.GetFramesPerMinute(), (unsigned int)ec3000Devices);
  String topic = mqttTopicBaseGW + "/status";
  PublishStream(topic, json, true);
  lastMqttStatus = millis();
  mqttStatusPending = false;
}

static void HandleGatewayStatus() {
  if (!mqttEnabled || !client.connected()) {
    return;
  }
  if (gatewayDiscoveryPending) {
    PublishGatewayDiscovery();
  }
  if (mqttStatusPending || millis() - lastMqttStatus >= MQTT_STATUS_INTERVAL_MS) {
    PublishGatewayStatus();
  }
}

// Home Assistant MQTT discovery for one EC3000 (retained, once per MQTT connection)
static void PublishEC3000Discovery(EC3000Tracker::Device *device) {
  word id = device->ID;
  PublishEC3000DiscoveryEntity(id, "sensor", "power", "Power", "power",
    F("\"unit_of_measurement\":\"W\",\"device_class\":\"power\",\"state_class\":\"measurement\","));
  PublishEC3000DiscoveryEntity(id, "sensor", "energy", "Energy", "energy",
    F("\"unit_of_measurement\":\"kWh\",\"device_class\":\"energy\",\"state_class\":\"total_increasing\","));
  PublishEC3000DiscoveryEntity(id, "binary_sensor", "state", "State", "state",
    F("\"payload_on\":\"ON\",\"payload_off\":\"OFF\",\"device_class\":\"power\","));
  PublishEC3000DiscoveryEntity(id, "sensor", "max_power", "Maximum power", "max_power",
    F("\"unit_of_measurement\":\"W\",\"device_class\":\"power\",\"entity_category\":\"diagnostic\","));
  PublishEC3000DiscoveryEntity(id, "sensor", "on_seconds", "On time", "on_seconds",
    F("\"unit_of_measurement\":\"s\",\"device_class\":\"duration\",\"state_class\":\"total_increasing\",\"entity_category\":\"diagnostic\","));
  PublishEC3000DiscoveryEntity(id, "sensor", "total_seconds", "Total time", "total_seconds",
    F("\"unit_of_measurement\":\"s\",\"device_class\":\"duration\",\"state_class\":\"total_increasing\",\"entity_category\":\"diagnostic\","));
  PublishEC3000DiscoveryEntity(id, "sensor", "resets", "Resets", "resets",
    F("\"state_class\":\"total_increasing\",\"entity_category\":\"diagnostic\","));
  PublishEC3000DiscoveryEntity(id, "sensor", "rssi", "RSSI", "rssi",
    F("\"unit_of_measurement\":\"dBm\",\"device_class\":\"signal_strength\",\"state_class\":\"measurement\",\"entity_category\":\"diagnostic\","));
  device->Discovered = true;
  logger.println(String(F("Home Assistant discovery sent for EC3000 ")) + EC3000IdString(id));
}

// One Home Assistant entity of a LaCrosse sensor, state from the plain topic <topic>/<ID>/<key>
static void PublishLaCrosseDiscoveryEntity(const String &idStr, const String &topicId, const String &deviceName, const char *component,
                                           const char *key, const char *name, const __FlashStringHelper *extraFlash) {
  String extra(extraFlash);
  char json[MQTT_JSON_SIZE];
  unsigned long expireAfter = secBetweenPublish * 3 > 300 ? secBetweenPublish * 3 : 300;
  snprintf_P(json, sizeof(json),
    PSTR("{\"name\":\"%s\",\"unique_id\":\"lgw_lacrosse_%s_%s\",\"state_topic\":\"%s/%s/%s\","
    "\"expire_after\":%lu,\"availability_topic\":\"%s/availability\",%s"
    "\"device\":{\"identifiers\":[\"lgw_lacrosse_%s\"],\"name\":\"%s\","
    "\"manufacturer\":\"La Crosse Technology\",\"model\":\"LaCrosse sensor\",\"via_device\":\"%s\"}}"),
    name, idStr.c_str(), key, mqttTopicBaseGW.c_str(), topicId.c_str(), key,
    expireAfter, mqttTopicBaseGW.c_str(), extra.c_str(),
    idStr.c_str(), deviceName.c_str(), GatewayDeviceId().c_str());
  String topic = String(HA_DISCOVERY_PREFIX) + "/" + component + "/lgw_lacrosse_" + idStr + "/" + key + "/config";
  PublishStream(topic, json, true);
}

// Home Assistant MQTT discovery for one LaCrosse sensor (retained, once per MQTT connection).
// Humidity only for sensors that send it (106 = no humidity sensor). A frame of the second channel
// (humidity 125) only adds the entity "Temperature 2" to the same device.
static void PublishLaCrosseDiscovery(const LaCrosse::Frame &frame) {
  String idStr = HexId(frame.ID);
  String topicId = LaCrosseTopicId(frame.ID);
  String deviceName = LaCrosseName(frame.ID);
  if (deviceName.length() == 0) {
    deviceName = "LaCrosse " + idStr;
  }
  if (frame.Humidity == LACROSSE_HUMIDITY_CHANNEL2) {
    PublishLaCrosseDiscoveryEntity(idStr, topicId, deviceName, "sensor", "temp2", "Temperature 2",
      F("\"unit_of_measurement\":\"\u00b0C\",\"device_class\":\"temperature\",\"state_class\":\"measurement\","));
    logger.println(String(F("Home Assistant discovery sent for LaCrosse ")) + idStr + F(" channel 2"));
    return;
  }
  PublishLaCrosseDiscoveryEntity(idStr, topicId, deviceName, "sensor", "temp", "Temperature",
    F("\"unit_of_measurement\":\"\u00b0C\",\"device_class\":\"temperature\",\"state_class\":\"measurement\","));
  if (frame.Humidity > 0 && frame.Humidity <= 100) {
    PublishLaCrosseDiscoveryEntity(idStr, topicId, deviceName, "sensor", "hum", "Humidity",
      F("\"unit_of_measurement\":\"%\",\"device_class\":\"humidity\",\"state_class\":\"measurement\","));
  }
  PublishLaCrosseDiscoveryEntity(idStr, topicId, deviceName, "binary_sensor", "weakBat", "Battery",
    F("\"payload_on\":\"1\",\"payload_off\":\"0\",\"device_class\":\"battery\","));
  PublishLaCrosseDiscoveryEntity(idStr, topicId, deviceName, "binary_sensor", "newBat", "New battery",
    F("\"payload_on\":\"1\",\"payload_off\":\"0\",\"entity_category\":\"diagnostic\","));
  logger.println(String(F("Home Assistant discovery sent for LaCrosse ")) + idStr);
}

// -- PCA301 -------------------------------------------------------------------
// Values: <topic>/PCA301/<ID> {"power":49.8,"energy":1.23,"state":"ON","channel":1} after every poll
// Switching: <topic>/PCA301/<ID>/set with ON or OFF. The table is created with the first PCA301 values.

static String Pca301IdString(const byte id[3]) {
  char buf[7];
  snprintf(buf, sizeof(buf), "%02X%02X%02X", id[0], id[1], id[2]);
  return String(buf);
}

static void ResetPca301Discovery() {
  for (byte i = 0; i < pca301EntryCount; i++) {
    pca301Entries[i].Discovered = false;
  }
}

static Pca301Entry *FindPca301(const byte id[3], bool create) {
  for (byte i = 0; i < pca301EntryCount; i++) {
    if (memcmp(pca301Entries[i].ID, id, 3) == 0) {
      return &pca301Entries[i];
    }
  }
  if (!create || pca301EntryCount >= MAX_PCA301_ENTRIES) {
    return nullptr;
  }
  if (pca301Entries == nullptr) {
    pca301Entries = new Pca301Entry[MAX_PCA301_ENTRIES];
  }
  Pca301Entry *e = &pca301Entries[pca301EntryCount++];
  memcpy(e->ID, id, 3);
  e->Channel = 0;
  e->Discovered = false;
  return e;
}

static void PublishPca301DiscoveryEntity(const String &idStr, const char *component, const char *key, const char *name,
                                         const char *valueKey, const String &extra) {
  char json[MQTT_JSON_SIZE];
  snprintf_P(json, sizeof(json),
    PSTR("{\"name\":\"%s\",\"unique_id\":\"lgw_pca301_%s_%s\",\"state_topic\":\"%s/PCA301/%s\","
    "\"value_template\":\"{{ value_json.%s }}\",\"availability_topic\":\"%s/availability\",%s"
    "\"device\":{\"identifiers\":[\"lgw_pca301_%s\"],\"name\":\"PCA301 %s\","
    "\"manufacturer\":\"ELV\",\"model\":\"PCA301\",\"via_device\":\"%s\"}}"),
    name, idStr.c_str(), key, mqttTopicBaseGW.c_str(), idStr.c_str(), valueKey, mqttTopicBaseGW.c_str(), extra.c_str(),
    idStr.c_str(), idStr.c_str(), GatewayDeviceId().c_str());
  String topic = String(HA_DISCOVERY_PREFIX) + "/" + component + "/lgw_pca301_" + idStr + "/" + key + "/config";
  PublishStream(topic, json, true);
}

static void PublishPca301Discovery(byte index) {
  Pca301Entry *e = &pca301Entries[index];
  String idStr = Pca301IdString(e->ID);
  PublishPca301DiscoveryEntity(idStr, "switch", "switch", "Switch", "state",
    String(F("\"payload_on\":\"ON\",\"payload_off\":\"OFF\",\"state_on\":\"ON\",\"state_off\":\"OFF\",\"command_topic\":\""))
    + mqttTopicBaseGW + F("/PCA301/") + idStr + F("/set\","));
  PublishPca301DiscoveryEntity(idStr, "sensor", "power", "Power", "power",
    F("\"unit_of_measurement\":\"W\",\"device_class\":\"power\",\"state_class\":\"measurement\","));
  PublishPca301DiscoveryEntity(idStr, "sensor", "energy", "Energy", "energy",
    F("\"unit_of_measurement\":\"kWh\",\"device_class\":\"energy\",\"state_class\":\"total_increasing\","));
  e->Discovered = true;
  logger.println(String(F("Home Assistant discovery sent for PCA301 ")) + idStr);
}

static void PublishPca301(const PCA301::Frame &frame) {
  Pca301Entry *e = FindPca301(frame.ID, true);
  if (e != nullptr) {
    e->Channel = frame.Channel;
  }
  if (!mqttEnabled || !client.connected()) {
    return;
  }
  if (e != nullptr && haDiscovery && !e->Discovered) {
    PublishPca301Discovery(e - pca301Entries);
  }
  char json[100];
  snprintf_P(json, sizeof(json), PSTR("{\"power\":%.1f,\"energy\":%.2f,\"state\":\"%s\",\"channel\":%u}"),
    frame.Power, frame.AccumulatedPower, frame.IsOn ? "ON" : "OFF", (unsigned int)frame.Channel);
  PublishStream(mqttTopicBaseGW + F("/PCA301/") + Pca301IdString(frame.ID), json, false);
}

static void HandlePca301Command(const char *topic, const byte *payload, unsigned int length) {
  String prefix = mqttTopicBaseGW + F("/PCA301/");
  String t = topic;
  if (!t.startsWith(prefix) || !t.endsWith(F("/set")) || t.length() != prefix.length() + 6 + 4) {
    return;
  }
  String idStr = t.substring(prefix.length(), prefix.length() + 6);
  String value;
  for (unsigned int i = 0; i < length && i < 8; i++) {
    value += (char)payload[i];
  }
  value.trim();
  value.toUpperCase();
  bool on = value == F("ON") || value == F("1");
  if (!on && value != F("OFF") && value != F("0")) {
    return;
  }
  byte id[3];
  for (byte i = 0; i < 3; i++) {
    id[i] = strtoul(idStr.substring(i * 2, i * 2 + 2).c_str(), nullptr, 16);
  }
  Pca301Entry *e = FindPca301(id, false);
  if (e == nullptr || !Pca301Active()) {
    logger.println(String(F("PCA301 ")) + idStr + F(" unknown, command ignored"));
    return;
  }
  byte data[10] = {e->Channel, 0x05, id[0], id[1], id[2], (byte)(on ? 1 : 0), 0xFF, 0xFF, 0xFF, 0xFF};
  pca301->GetUsedRadio()->EnableReceiver(false);
  pca301->SendPayload(data, false);
  pca301->GetUsedRadio()->EnableReceiver(true);
  logger.println(String(F("PCA301 ")) + idStr + (on ? F(" on") : F(" off")) + F(" via MQTT"));
}
#endif

// GET /api/data: state of the gateway, the EC3000 and the LaCrosse sensors as JSON
// POST /api/lacrosse/remove?id=1A removes a sensor from the Live page and its Home Assistant device
// (empty retained discovery configs). If the sensor is real, it comes back with its next frames.
static void HandleLaCrosseRemove(ESP8266WebServer *server) {
  String id = server->arg("id");
  id.trim();
  char *rest;
  unsigned long value = strtoul(id.c_str(), &rest, 16);
  bool ok = id.length() > 0 && *rest == '\0' && value < MAX_LACROSSE_SENSORS;
  if (ok) {
    for (byte i = 0; i < MAX_LACROSSE_ENTRIES; i++) {
      if (laCrosseEntries[i].Used && laCrosseEntries[i].ID == value) laCrosseEntries[i].Used = false;
    }
    activeChannel[value / 8] &= ~(1 << (value % 8));
    sensorRxTime[value] = 0;
    sensorRxTime2[value] = 0;
    laCrosseDiscovered[value / 32] &= ~(1UL << (value % 32));
    laCrosseDiscovered2[value / 32] &= ~(1UL << (value % 32));
#ifdef USE_MQTT_Pubsub
    if (mqttEnabled && client.connected()) {
      String idStr = HexId(value);
      static const char *const entities[][2] = {{"sensor", "temp"}, {"sensor", "temp2"}, {"sensor", "hum"}, {"binary_sensor", "weakBat"}, {"binary_sensor", "newBat"}};
      for (byte i = 0; i < 5; i++) {
        String topic = String(HA_DISCOVERY_PREFIX) + "/" + entities[i][0] + "/lgw_lacrosse_" + idStr + "/" + entities[i][1] + "/config";
        PublishStream(topic, "", true);
      }
    }
#endif
    logger.println(String(F("LaCrosse ")) + HexId(value) + F(" removed from the Live page"));
  }
  server->send(200, "application/json", ok ? F("{\"ok\":true}") : F("{\"ok\":false}"));
}

static void HandleApiData(ESP8266WebServer *server) {
  server->setContentLength(CONTENT_LENGTH_UNKNOWN);
  server->sendHeader("Cache-Control", "no-cache");
  server->send(200, "application/json", "");

  char buf[400];
  bool mqttConnected = false;
#ifdef USE_MQTT_Pubsub
  mqttConnected = mqttEnabled && client.connected();
#endif
  snprintf_P(buf, sizeof(buf),
    PSTR("{\"version\":\"%s\",\"uptime\":%lu,\"wifiRssi\":%d,\"ip\":\"%s\",\"mqttEnabled\":%s,\"mqtt\":%s,"
    "\"freeHeap\":%u,\"maxFreeBlock\":%u,\"resetReason\":\"%s\",\"framesPerMinute\":%u,\"lacrosseRejected\":%lu,\"ec3000\":["),
    PROGVERS, millis() / 1000, WiFi.RSSI(), WiFi.localIP().toString().c_str(),
    mqttEnabled ? "true" : "false", mqttConnected ? "true" : "false",
    ESP.getFreeHeap(), ESP.getMaxFreeBlockSize(), ESP.getResetReason().c_str(),
    (unsigned int)stateManager.GetFramesPerMinute(), laCrosseRejected);
  server->sendContent(buf);

  bool first = true;
  float history[EC3000Tracker::HISTORY_LEN];
  for (byte i = 0; ec3000Tracker != nullptr && i < ec3000Tracker->GetCapacity(); i++) {
    EC3000Tracker::Device *d = ec3000Tracker->GetAt(i);
    if (!d->Used || !d->Confirmed) {
      continue;
    }
    const EC3000::Frame &f = d->Last;
    snprintf_P(buf, sizeof(buf),
      PSTR("%s{\"id\":\"%s\",\"name\":\"%s\",\"power\":%.1f,\"maxPower\":%.1f,\"energy\":%.3f,"
      "\"onSeconds\":%lu,\"totalSeconds\":%lu,\"resets\":%u,\"on\":%s,\"rssi\":%d,\"rfm\":%u,"
      "\"age\":%lu,\"accepted\":%lu,\"rejected\":%lu,\"history\":["),
      first ? "" : ",", EC3000IdString(d->ID).c_str(), ec3000Tracker->GetName(d->ID).c_str(),
      f.Power, f.MaximumPower, f.Consumption, (unsigned long)f.OnSeconds, (unsigned long)f.TotalSeconds,
      (unsigned int)f.NumberOfResets, f.IsOn ? "true" : "false", d->RSSI, (unsigned int)d->Rfm,
      (millis() - d->LastSeen) / 1000, d->Accepted, d->Rejected);
    first = false;
    String values = buf;
    byte count = ec3000Tracker->GetHistory(d, history);
    for (byte h = 0; h < count; h++) {
      if (h > 0) {
        values += ',';
      }
      values += String(history[h], 1);
    }
    values += F("]}");
    server->sendContent(values);
  }

  server->sendContent("],\"lacrosse\":[");
  first = true;
  for (byte i = 0; i < MAX_LACROSSE_ENTRIES; i++) {
    LaCrosseEntry *e = &laCrosseEntries[i];
    if (!e->Used) {
      continue;
    }
    snprintf_P(buf, sizeof(buf),
      PSTR("%s{\"id\":\"%02X\",\"rawId\":\"%02X\",\"name\":\"%s\",\"hasTemperature\":%s,\"temperature\":%.1f,\"humidity\":%u,"
      "\"hasTemperature2\":%s,\"temperature2\":%.1f,\"age2\":%lu,\"newBattery\":%s,\"weakBattery\":%s,\"rssi\":%d,\"age\":%lu}"),
      first ? "" : ",", e->ID, e->RawID, LaCrosseName(e->ID).c_str(), e->HasChannel1 ? "true" : "false", e->Temperature,
      (unsigned int)e->Humidity, e->HasChannel2 ? "true" : "false", e->HasChannel2 ? e->Temperature2 : 0.0f,
      e->HasChannel2 ? (millis() - e->LastSeen2) / 1000 : 0UL,
      e->NewBattery ? "true" : "false", e->WeakBattery ? "true" : "false", e->RSSI, (millis() - e->LastSeen) / 1000);
    first = false;
    server->sendContent(buf);
  }
  if (batteryChangeId >= 0) {
    snprintf_P(buf, sizeof(buf), PSTR("],\"batteryChange\":{\"id\":\"%02X\",\"remaining\":%lu}}"), batteryChangeId,
      (BATTERY_CHANGE_WINDOW_MS - (millis() - batteryChangeStart)) / 1000);
    server->sendContent(buf);
  } else {
    server->sendContent("],\"batteryChange\":null}");
  }
  server->sendContent("");
}

static void HandleEC3000Frame(const EC3000::Frame &frame, int rssi, byte rfmNum) {
  if (ec3000Tracker == nullptr) {
    ec3000Tracker = new EC3000Tracker();
    ec3000Tracker->SetNames(ec3000NamesSetting, ec3000OnlyKnownSetting);
    ec3000NamesSetting = String();
    logger.println(F("First EC3000 frame: EC3000 tracking started"));
  }
  if (!ec3000Tracker->IsAllowed(frame.ID)) {
    // "only known IDs" is set and this ID is not in the list
    return;
  }
  bool accepted;
  String reason;
  EC3000Tracker::Device *device = ec3000Tracker->Update(frame, rssi, rfmNum, accepted, reason);
  if (reason.length() > 0) {
    // frame has a valid CRC but implausible values
    String message = "EC3000 " + EC3000IdString(frame.ID) + " discarded: " + reason;
    logger.println(message);
#ifdef USE_MQTT_Pubsub
    if (mqttEnabled && client.connected()) {
      String topic = mqttTopicBaseGW + "/EC3000/debug";
      client.publish(topic.c_str(), message.c_str());
    }
#endif
  }
#ifdef USE_MQTT_Pubsub
  if (accepted && mqttEnabled && client.connected() && ec3000Tracker->ShouldPublish(device, secBetweenPublish * 1000UL)) {
    if (haDiscovery && !device->Discovered) {
      PublishEC3000Discovery(device);
    }
    PublishEC3000Mqtt(device);
  }
#endif
}

bool HandleReceivedData(RFMxx *rfm) {
  byte rfmNum = GetRfmNumber(rfm);
  bool result = false;

  // On the stack instead of new[] for every frame (keeps the small ESP8266 heap from fragmenting).
  // The FIFO holds at most 250 bytes (RFM95W), the decoders read up to 16 bytes, so the rest is zeroed.
  byte payload[256];
  memset(payload, 0, sizeof(payload));
  rfm->EnableReceiver(false);
  byte payloadSize = rfm->GetPayload(payload);
  rfm->EnableReceiver(true);

  if(rfm->GetRadioType() == RFMxx::RadioType::RFM95W && payloadSize >= 3 && memcmp(payload, "OK ", 3) == 0) {
    String payloadString;
    payloadString.reserve(payloadSize + 8);
    for(int i = 0; i < payloadSize; i++) {
      payloadString += (char)payload[i];
    }
    payloadString += " ";
    payloadString += rfm->GetRSSI();
    Dispatch(payloadString, payloadString, rfmNum);

    return true;
  }
  else {
    if(LaCrosse::IsValidDataRate(rfm->GetDataRate())) {
      LaCrosse::Frame laCrosseFrame;
      LaCrosse::DecodeFrame(payload, &laCrosseFrame);
      if(laCrosseFrame.IsValid && ConfirmLaCrosseFrame(laCrosseFrame)) {
        byte rawId = laCrosseFrame.ID;
        ApplyLaCrosseMap(laCrosseFrame);
        RecordLaCrosse(laCrosseFrame, rawId, rfm->GetPacketRSSI());
#ifdef USE_MQTT_Pubsub
        PublishLaCrosseMqtt(laCrosseFrame);
#endif
      }
    }

    if(ANALYZE_FRAMES > 0) {
      unsigned long dataRate = rfm->GetDataRate();
      if(bitRead(ANALYZE_FRAMES, 0) && LaCrosse::IsValidDataRate(dataRate)) {
        String laCrosseAnalysisString = LaCrosse::AnalyzeFrame(payload);
        logger.println(laCrosseAnalysisString);
      }
      if(bitRead(ANALYZE_FRAMES, 1) && TX22IT::IsValidDataRate(dataRate)) {
        logger.println(TX22IT::AnalyzeFrame(payload));
      }
      if(bitRead(ANALYZE_FRAMES, 2) && WS1080::IsValidDataRate(dataRate)) {
        logger.println(WS1080::AnalyzeFrame(payload));
      }
      if(bitRead(ANALYZE_FRAMES, 3) && EMT7110::IsValidDataRate(dataRate)) {
        logger.println(EMT7110::AnalyzeFrame(payload));
      }
      if(bitRead(ANALYZE_FRAMES, 4) && LevelSenderLib::IsValidDataRate(dataRate)) {
        logger.println(LevelSenderLib::AnalyzeFrame(payload));
      }
      if(bitRead(ANALYZE_FRAMES, 5) && CustomSensor::IsValidDataRate(dataRate)) {
        logger.println(CustomSensor::AnalyzeFrame(payload));
      }
      if(bitRead(ANALYZE_FRAMES, 6) && EC3000::IsValidDataRate(dataRate)) {
        logger.println(EC3000::AnalyzeFrame(payload));
      }
      if(bitRead(ANALYZE_FRAMES, 7) && PCA301::IsValidDataRate(dataRate) && Pca301Active()) {
        logger.println(pca301->AnalyzeFrame(payload));
      }
    }

    if(PASS_PAYLOAD == 1) {
      if (DebugHelper::enabled) {
          for(int i = 0; i < payloadSize; i++) {
              Serial.print(payload[i], HEX);
              Serial.print(F(" "));
          }
          Serial.println();
      }
    }
    else {
      if (DebugHelper::enabled) {
        Serial.print(F("\r\nEnd receiving, HEX raw data: "));
        for(int i = 0; i < 16; i++) {
          Serial.print(payload[i], HEX);
          Serial.print(F(" "));
        }
        Serial.println();

        String raw = rfm->GetRadioName() + ": ";
        for(int i = 0; i < 5; i++) {
          String bt = String(payload[i], HEX);
          bt = bt.length() == 1 ? ("0" + bt) : bt;
          raw += bt;
          raw += " ";
        }
        raw.toUpperCase();
        logger.println(raw);
      }

      String data = "";
      byte frameLength = 16;

      // Try LaCrosse like TX29DTH
      if(data.length() == 0 && LaCrosse::IsValidDataRate(rfm->GetDataRate())) {
        data = LaCrosse::GetFhemDataString(payload);
        frameLength = LaCrosse::FRAME_LENGTH;
      }

      // Try EC3000
      if(data.length() == 0 && EC3000::IsValidDataRate(rfm->GetDataRate())) {
        EC3000::Frame ec3000Frame;
        data = EC3000::GetFhemDataString(payload, &ec3000Frame);
        frameLength = EC3000::FRAME_LENGTH;
        if(data.length() > 0) {
          HandleEC3000Frame(ec3000Frame, rfm->GetPacketRSSI(), rfmNum);
        }
      }

      // Try TX22IT (WS 1600)
      if(data.length() == 0 && TX22IT::IsValidDataRate(rfm->GetDataRate())) {
        data = TX22IT::GetFhemDataString(payload);
        frameLength = TX22IT::GetFrameLength(payload);
      }

      // Try WS 1080
      if(data.length() == 0 && WS1080::IsValidDataRate(rfm->GetDataRate())) {
        data = WS1080::GetFhemDataString(payload);
        frameLength = WS1080::FRAME_LENGTH;
      }

      // Try LevelSender
      if(data.length() == 0 && LevelSenderLib::IsValidDataRate(rfm->GetDataRate())) {
        data = LevelSenderLib::GetFhemDataString(payload);
        frameLength = LevelSenderLib::FRAME_LENGTH;
      }

      // Try EMT7110
      if(data.length() == 0 && EMT7110::IsValidDataRate(rfm->GetDataRate())) {
        data = EMT7110::GetFhemDataString(payload);
        frameLength = EMT7110::FRAME_LENGTH;
      }

      // Try TX38IT
      if(data.length() == 0 && TX38IT::IsValidDataRate(rfm->GetDataRate())) {
        data = TX38IT::GetFhemDataString(payload);
        frameLength = TX38IT::FRAME_LENGTH;
      }

      // Try WT440XH
      if(data.length() == 0 && WT440XH::IsValidDataRate(rfm->GetDataRate())) {
        data = WT440XH::GetFhemDataString(payload);
        frameLength = WT440XH::FRAME_LENGTH;
      }

      // Try UniversalSensor
      if(data.length() == 0 && UniversalSensor::IsValidDataRate(rfm->GetDataRate())) {
        data = UniversalSensor::GetFhemDataString(payload);
        frameLength = UniversalSensor::FRAME_LENGTH;
      }

      // Try CustomSensor
      if(data.length() == 0 && CustomSensor::IsValidDataRate(rfm->GetDataRate())) {
        data = CustomSensor::GetFhemDataString(payload);
        frameLength = CustomSensor::GetFrameLength(payload);
      }

      // Try PCA301
      if(Pca301Active() && data.length() == 0 && PCA301::IsValidDataRate(rfm->GetDataRate())) {
        data = pca301->GetFhemDataString(payload);
        frameLength = 12;
#ifdef USE_MQTT_Pubsub
        PCA301::Frame pcaFrame;
        if (pca301->TakeValues(pcaFrame)) {
          PublishPca301(pcaFrame);
        }
#endif
      }

      if(data.length() > 0) {
        result = true;

        String raw = "";
        for(int i = 0; i < frameLength; i++) {
          String bt = String(payload[i], HEX);
          bt = bt.length() == 1 ? ("0" + bt) : bt;
          raw += bt;
          raw += i + 1 < frameLength ? " " : "";
        }
        raw.toUpperCase();

        Dispatch(data, raw, rfmNum);
      }
    } 
  }

  return result;
}

void HandleDataRateToggle(RFMxx *rfm, unsigned long *lastToggle, unsigned long *dataRate) {
  if (rfm->ToggleInterval > 0) {
    // After about 50 days millis() will overflow to zero 
    if (millis() < *lastToggle) {
      *lastToggle = 0;
    }

    if (millis() > *lastToggle + rfm->ToggleInterval * 1000 && rfm->ToggleMode > 0) {
      // Bits 1: 17.241 kbps, 2 : 9.579 kbps, 4 : 8.842 kbps, 8 : 20.000 kbps

      HashMap<unsigned long, unsigned long, 4> dataRates;
      if (rfm->ToggleMode & 1) {
        dataRates.Put(17241, 17241);
      }
      if (rfm->ToggleMode & 2) {
        dataRates.Put(9579, 9579);
        if (dataRates.Size() > 0) {
          *dataRates.GetValuePointerAt(dataRates.Size() - 2) = 9579;
        }
      }
      if (rfm->ToggleMode & 4) {
        dataRates.Put(8842, 8842);
        if (dataRates.Size() > 0) {
          *dataRates.GetValuePointerAt(dataRates.Size() - 2) = 8842;
        }
      }
      if (rfm->ToggleMode & 8) {
        dataRates.Put(20000, 20000);
        if (dataRates.Size() > 0) {
          *dataRates.GetValuePointerAt(dataRates.Size() - 2) = 20000;
        }
      }
      *dataRates.GetValuePointerAt(dataRates.Size() - 1) = dataRates.GetKeyAt(0);

      *dataRate = dataRates.Get(rfm->GetDataRate(), 0);
      if (*dataRate == 0) {
        *dataRate = 17241;
      }

      SetDataRate(rfm, *dataRate);
      *lastToggle = millis();

    }
  }
}

void HandleProgressRequest(byte action, unsigned long offset, unsigned long maxValue, String message) {
  if (display.IsConnected()) {
    switch (action) {
    case 1:
      display.PushContent();
      display.ShowProgress(maxValue, message);
      break;

    case 2:
      display.MoveProgress(offset);
      break;

    case 3:
      display.PopContent();
      break;

    default:
      break;
    }

  }

}

void updateNetworkTime() {
  configTime(MY_TZ, MY_NTP_SERVER);
  logger.println(F("NTP: configTime gesetzt"));
}

void TryConnectWIFI(String ctSSID, String ctPass, byte nbr, uint16_t timeout) {
  if (ctSSID.length() > 0 && ctSSID != "---") {
    unsigned long startMillis = millis();
    int numSsid = -1;
    uint8_t *thisBssid;
    (void)thisBssid;
    WiFi.setAutoReconnect(true);

    numSsid = scanWifi(ctSSID);

    logger.println("");
    logger.print(F("SSID ") + ctSSID + F(" search result - #: ") + String(numSsid)
      + F(", ch: ") + String(channel) + F(", rssi: ") + String(rssi) + F(", bssid: "));
    LogBssid(bssid);;

    if (rssi != -999) {
      logger.println(F("Connecting to bssid"));
      WiFi.begin(ctSSID.c_str(), ctPass.c_str(), channel, bssid, true);
    }
    else {
      logger.println(F("Connecting to ssid"));
      WiFi.begin(ctSSID.c_str(), ctPass.c_str());
    }

    logger.print(F("Connected to ch: ") + String(WiFi.channel())
      + F(", rssi: ") + String(WiFi.RSSI()) + F(", bssid: "));
    LogBssid(WiFi.BSSID());

    logger.println(String(F("Connect ")) + String(timeout) + F(" seconds to an AP (SSID ") + String(nbr) + F(")"));
    esp.SwitchLed(true, true);
    if (display.IsConnected()) {
      display.ShowProgress(timeout * 2, "Connect WiFi (" + String(nbr) + ")");
    }
    if (nextion.IsConnected()) {
      nextion.ShowProgress(timeout * 2, "Connect WiFi (" + String(nbr) + ")");
    }
    uint16_t retryCounter = 0;
    while (retryCounter < timeout * 2 && WiFi.status() != WL_CONNECTED) {
      retryCounter++;
      delay(500);
      ESP.wdtFeed();
      yield();
      logger.print(F("."));
      esp.SwitchLed(retryCounter % 2 == 0, true);
      if (display.IsConnected()) {
        display.MoveProgress();
      }
      if (nextion.IsConnected()) {
        nextion.MoveProgress();
      }
    }
    if (WiFi.status() == WL_CONNECTED) {
      stateManager.SetWiFiConnectTime((millis() - startMillis) / 1000.0);
    }
    
    esp.SwitchLed(false, true);
    if (display.IsConnected()) {
      display.HideProgress();
    }
    if (nextion.IsConnected()) {
      ////nextion.HideProgress();
    }
  }
}

[[maybe_unused]] static void RunConfigPortal(Settings &settings, const String &apName) {
  logger.println(F("Starte Konfigurations-Hotspot..."));
  logger.println(String(F("AP-Name: ")) + apName);

  WiFi.persistent(false);
  WiFi.disconnect(true);
  ets_delay_us(200000UL); // 200 ms
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(AP_IP, AP_IP, AP_SUBNET);
  WiFi.softAP(apName.c_str());
  ets_delay_us(500000UL); // 500 ms

  logger.println(F("Hotspot aktiv. Oeffne http://192.168.4.1"));
  if (display.IsConnected()) {
    display.Print("WiFi Setup", DisplayArea_Line1, OLED::Alignments::Center);
    display.Print("192.168.4.1", DisplayArea_Line2, OLED::Alignments::Center);
  }

  ESP8266WebServer portalServer(80);

  // Liefert Scan-Ergebnis als HTML-Optionen
  auto buildSsidOptions = []() -> String {
    int n = WiFi.scanNetworks(false, true);
    String opts = "";
    for (int i = 0; i < n; i++) {
      String ssid = WiFi.SSID(i);
      ssid.replace("&", "&amp;");                   // a WiFi name is foreign text: escape it for HTML
      ssid.replace("\"", "&quot;");
      ssid.replace("'", "&#39;");
      ssid.replace("<", "&lt;");
      ssid.replace(">", "&gt;");
      opts += "<option value=\"" + ssid + "\">" + ssid +
              " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
    }
    WiFi.scanDelete();
    return opts;
  };

  String ssidOptions = buildSsidOptions();

  portalServer.on("/", HTTP_GET, [&]() {
    String html = F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
      "<meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<title>LaCrosse WiFi Setup</title>"
      "<style>body{font-family:sans-serif;max-width:400px;margin:40px auto;padding:0 16px}"
      "h2{color:#01696f}input,select{width:100%;padding:8px;margin:8px 0;box-sizing:border-box;border:1px solid #ccc;border-radius:4px}"
      "button{width:100%;padding:10px;background:#01696f;color:#fff;border:none;border-radius:4px;font-size:1em;cursor:pointer}"
      "button:hover{background:#0c4e54}.info{color:#777;font-size:.9em}</style></head>"
      "<body><h2>&#x1F4F6; LaCrosse WiFi Setup</h2>"
      "<form method='POST' action='/save'>"
      "<label>WLAN (SSID)</label>"
      "<select name='ssid' id='ssid'>");
    html += ssidOptions;
    html += F("</select>"
      "<label>Passwort</label>"
      "<input type='password' name='pass' placeholder='WLAN-Passwort'>"
      "<button type='submit'>&#x1F517; Verbinden &amp; Speichern</button>"
      "</form>"
      "<p class='info'>Nach dem Speichern verbindet sich das Ger&auml;t mit dem WLAN "
      "und der Hotspot wird beendet.</p>"
      "</body></html>");
    portalServer.send(200, "text/html", html);
  });

  // Erneut scannen (AJAX-Refresh nicht noetig, Seite reloadbar)
  portalServer.on("/scan", HTTP_GET, [&]() {
    ssidOptions = buildSsidOptions();
    portalServer.sendHeader("Location", "/");
    portalServer.send(302, "text/plain", "");
  });

  bool gotCredentials = false;
  String newSSID, newPass;

  portalServer.on("/save", HTTP_POST, [&]() {
    newSSID = portalServer.arg("ssid");
    newPass = portalServer.arg("pass");
    newSSID.trim();

    if (newSSID.length() > 0) {
      String html = F("<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'>"
        "<title>Gespeichert</title>"
        "<style>body{font-family:sans-serif;max-width:400px;margin:40px auto;padding:0 16px}"
        "h2{color:#01696f}</style></head>"
        "<body><h2>&#x2705; Daten gespeichert!</h2>"
        "<p>Verbinde mit <b>");
      html += newSSID;
      html += F("</b>...<br>Der Hotspot wird in K&uuml;rze beendet.</p></body></html>");
      portalServer.send(200, "text/html", html);
      gotCredentials = true;
    } else {
      portalServer.send(400, "text/plain", "SSID fehlt");
    }
  });

  portalServer.onNotFound([&]() {
    portalServer.sendHeader("Location", "/");
    portalServer.send(302, "text/plain", "");
  });

  portalServer.begin();
  logger.println(F("Konfigurations-Webserver gestartet"));

  unsigned long portalStart = millis();
  const unsigned long PORTAL_TIMEOUT_MS = 300000UL; // 5 Minuten

  while (!gotCredentials) {
    portalServer.handleClient();
    ESP.wdtFeed();
    // FIX: yield() -> ets_delay_us (kein panic bei deaktivierten Interrupts)
    ets_delay_us(5000UL); // 5 ms
    if (millis() - portalStart > PORTAL_TIMEOUT_MS) {
      logger.println(F("Konfigurations-Timeout - Neustart"));
      ets_delay_us(500000UL);
      ESP.restart();
    }
  }

  portalServer.stop();
  ets_delay_us(500000UL);

  // Credentials speichern
  settings.Add("ctSSID", newSSID);
  settings.Add("ctPASS", newPass);
  settings.Write();
  logger.println(String(F("WiFi-Daten gespeichert: SSID='")) + newSSID + F("'"));

  WiFi.softAPdisconnect(true);
  delay(200);
}

// ============================================================
//  dbgStep: schreibt Schrittnummer in RTC-RAM – ueberlebt Crash
//  Beim naechsten Boot siehst du STEP N in der Debugausgabe.
// ============================================================
static void dbgStep(uint32_t step, const char* desc) {
  uint32_t flag = 0xDEADBEEFUL;
  ESP.rtcUserMemoryWrite(0, &flag, sizeof(flag));
  ESP.rtcUserMemoryWrite(1, &step, sizeof(step));
  if (!DebugHelper::isEnabled()) return;
  Serial.printf_P(PSTR("[DBG] >>> STEP %u: %s  Heap=%u ContStack=%u\n"),
    (unsigned)step, desc, ESP.getFreeHeap(), ESP.getFreeContStack());
  Serial.flush();
}

static CaptivePortal captivePortal;

static bool StartWifi(Settings &settings) {

  String hostName = settings.Get("HostName", "LaCrosseGateway");
  String apName   = hostName + "_" + String(ESP.getChipId(), HEX);

  String ctSSID = settings.Get("ctSSID", "---");
  String ctPASS = settings.Get("ctPASS", "");
  ctSSID.trim();

  bool isFirstSetup = (ctSSID.length() == 0 || ctSSID == "---");

  if (!isFirstSetup) {
    // FIX 1: WiFi.begin mit true statt false
    logger.println(String(F("Verbinde mit SSID: ")) + ctSSID);
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);

    int numSsid = scanWifi(ctSSID);
    logger.println(F(""));
    logger.print(F("SSID search - #: ")); logger.print(String(numSsid));
    logger.print(F(", ch: ")); logger.print(String(channel));
    logger.print(F(", rssi: ")); logger.println(String(rssi));

    if (rssi != -999) {
      WiFi.begin(ctSSID.c_str(), ctPASS.c_str(), channel, bssid, true);
    } else {
      WiFi.begin(ctSSID.c_str(), ctPASS.c_str());
    }

    if (display.IsConnected()) display.ShowProgress(60, "Connect WiFi");
    if (nextion.IsConnected())  nextion.ShowProgress(60, "Connect WiFi");

    uint16_t retryCounter = 0;
    unsigned long startMs = millis();
    while (retryCounter < 120 && WiFi.status() != WL_CONNECTED) {
      retryCounter++;
      delay(500);
      ESP.wdtFeed();
      yield();
      logger.print(F("."));
      if (display.IsConnected()) display.MoveProgress();
      if (nextion.IsConnected())  nextion.MoveProgress();
    }

    if (display.IsConnected()) display.HideProgress();

    if (WiFi.status() == WL_CONNECTED) {
      stateManager.SetWiFiConnectTime((millis() - startMs) / 1000.0);
      logger.println(F(""));
      logger.println(F("connected :-)"));
      logger.print(F("IP: "));
      logger.println(WiFi.localIP().toString());

      String hn = settings.Get("HostName", "LaCrosseGateway");
      WiFi.hostname(hn);
      stateManager.SetHostname(hn);

      String staticIP   = settings.Get("staticIP",   "");
      String staticMask = settings.Get("staticMask",  "");
      String staticGW   = settings.Get("staticGW",    "");
      String staticDNS  = settings.Get("staticDNS",   "");
      bool useStaticIP = (staticIP.length() >= 7 && staticMask.length() >= 7 && staticGW.length() >= 7);
      if (!useStaticIP) {
        logger.println(F("Using DHCP"));
      } else {
        logger.println(String(F("Static IP: ")) + staticIP + F(" / ") + staticMask + F(" GW ") + staticGW);
        IPAddress dnsIP = staticDNS.length() >= 7
          ? HTML::IPAddressFromString(staticDNS)
          : HTML::IPAddressFromString(staticGW);
        WiFi.config(
          HTML::IPAddressFromString(staticIP),
          HTML::IPAddressFromString(staticGW),
          HTML::IPAddressFromString(staticMask),
          dnsIP
        );
      }

      if (display.IsConnected()) {
        display.Print("LGW V" + stateManager.GetVersion(), DisplayArea_Line1, OLED::Alignments::Center);
        display.Print(WiFi.localIP().toString(), DisplayArea_Line2, OLED::Alignments::Center);
        display.SetWifiFlag(true);
      }
      if (nextion.IsConnected()) {
        nextion.Print("LGW V" + stateManager.GetVersion() + "\r\n" + WiFi.localIP().toString());
      }

      if (settings.GetBool("UseMDNS")) {
        logger.println(F("Starting MDNS"));
        MDNS.begin("esp8266-ota", WiFi.localIP());
        MDNS.addService("arduino", "tcp", OTA_PORT);
        MDNS.addService("http", "tcp", FRONTEND_PORT);
      }

      USE_WIFI = 1;
      return true;

    } else {
      logger.println(F(""));
      logger.println(F("Verbindung fehlgeschlagen - starte CaptivePortal"));
      if (WiFi.status() == WL_WRONG_PASSWORD) {
        logger.println(F("Falsches Passwort - SSID geloescht"));
        settings.Add("ctSSID", "---");
        settings.Write();
      }
    }

  } else {
    logger.println(F("Keine SSID konfiguriert - starte CaptivePortal"));
  }

  // ── CaptivePortal starten ─────────────────────────────────────────────────
  if (display.IsConnected()) {
    display.Print("WiFi Setup", DisplayArea_Line1, OLED::Alignments::Center);
    display.Print("192.168.4.1", DisplayArea_Line2, OLED::Alignments::Center);
  }

  dbgStep(10, "Vor captivePortal.Begin()");
  Serial.printf_P(PSTR("[DBG] AP-Name=%s  Heap=%u  ContStack=%u\n"),
    apName.c_str(), ESP.getFreeHeap(), ESP.getFreeContStack());
  Serial.flush();

  settings.Add("ctSSID", "---");
  settings.Write();
  logger.println(F("SSID auf '---' vorgemerkt - Portal-Timeout fuehrt zu erneutem Portal"));

  captivePortal.Begin(&settings, &logger, apName, 300); // 300s = 5 Min Timeout

  dbgStep(11, "Nach captivePortal.Begin() - Webserver laeuft");
  logger.println(F("CaptivePortal aktiv - warte auf WLAN-Konfiguration..."));
  logger.println(F("Oeffne http://192.168.4.1 im Browser"));

  while (!captivePortal.IsDone()) {
    captivePortal.Handle();
    ESP.wdtFeed();
    yield();
  }

  captivePortal.End();
  USE_WIFI = 0;
  return false;
}

static void StopWifi() {
  WiFi.mode(WiFiMode::WIFI_OFF);
  USE_WIFI = 0;
}

String CommandHandler(String command) {
  command = HTML::UTF8ToASCII(command);
  for (uint16_t i = 0; i < command.length(); i++) {
    HandleSerialPort(command.charAt(i));
  }
  stateManager.ResetLastFullKVPUpdate();
  return "";
}

void CheckRFM(byte nbr, RFMxx *rfm, unsigned long dataRate, Settings *settings, long freqKHz = 0) {
  if (!rfm->IsConnected()) return;

  if (rfm->GetRadioType() == RFMxx::RadioType::RFM95W) {
    rfm->InitializeLoRa();
    rfm->SetFrequency(freqKHz > 0 ? freqKHz : 868200);

    static const struct { const char *name; RFMxx::SpreadingFactor sf; } sfTable[] = {
      {"SF6",  RFMxx::SpreadingFactor::SF6 },
      {"SF7",  RFMxx::SpreadingFactor::SF7 },
      {"SF8",  RFMxx::SpreadingFactor::SF8 },
      {"SF9",  RFMxx::SpreadingFactor::SF9 },
      {"SF10", RFMxx::SpreadingFactor::SF10},
      {"SF11", RFMxx::SpreadingFactor::SF11},
      {"SF12", RFMxx::SpreadingFactor::SF12}
    };
    String sfValue = settings->Get("SF95", "SF7");
    for (auto &e : sfTable) {
      if (sfValue == e.name) { rfm->SetSpreadingFactor(e.sf); break; }
    }

    static const struct { const char *name; RFMxx::Bandwidth bw; } bwTable[] = {
      {"7.8",   RFMxx::Bandwidth::BW7_8  },
      {"10.4",  RFMxx::Bandwidth::BW10_4 },
      {"15.6",  RFMxx::Bandwidth::BW15_6 },
      {"20.8",  RFMxx::Bandwidth::BW20_8 },
      {"31.25", RFMxx::Bandwidth::BW31_25},
      {"41.7",  RFMxx::Bandwidth::BW41_7 },
      {"62.6",  RFMxx::Bandwidth::BW62_5 },
      {"125",   RFMxx::Bandwidth::BW125  },
      {"250",   RFMxx::Bandwidth::BW250  },
      {"500",   RFMxx::Bandwidth::BW500  }
    };
    String bwValue = settings->Get("BW95", "125");
    for (auto &e : bwTable) {
      if (bwValue == e.name) { rfm->SetBandwidth(e.bw); break; }
    }

  } else {
    rfm->InitializeLaCrosse();
    rfm->SetFrequency(freqKHz > 0 ? freqKHz : INITIAL_FREQ);
    SetDataRate(rfm, dataRate);
  }

  rfm->EnableReceiver(true);
  logger.print(F("Radio #"));
  logger.print(String(nbr));
  logger.print(F(" found: "));
  logger.println(rfm->GetRadioName());
}

bool IsMqttConfigured(Settings& settings) {
  String server = settings.Get("serverIpMqtt", "");
  String topic  = settings.Get("topic", "");
  server.trim();
  topic.trim();
  return server.length() > 0 && server != "---" && topic.length() > 0;
}


void setup(void) {
  ESP.wdtDisable();
  Serial.begin(57600);
  delay(200);

  // ================================================================
  //  DEBUG: Letzten Crash-Schritt aus RTC-RAM lesen (ueberlebt Reset)
  // ================================================================
  {
    uint32_t crashFlag = 0, crashStep = 0;
    ESP.rtcUserMemoryRead(0, &crashFlag, sizeof(crashFlag));
    ESP.rtcUserMemoryRead(1, &crashStep, sizeof(crashStep));
    uint32_t z = 0;
    ESP.rtcUserMemoryWrite(0, &z, sizeof(z));
    Serial.println(F("\n\n=========================================="));
    Serial.println(F("  LaCrosseGateway  DEBUG-BUILD  v1.36.49+fix"));
    Serial.println(F("=========================================="));
    Serial.print(F("[DBG] Reset reason : ")); Serial.println(ESP.getResetReason());
    Serial.print(F("[DBG] Reset info   : ")); Serial.println(ESP.getResetInfo());
    if (crashFlag == 0xDEADBEEFUL) {
      Serial.println(F("[DBG] !!! LETZTER BOOT WAR EIN CRASH !!!!!"));
      Serial.print(F("[DBG] Crash nach setup()-STEP: ")); Serial.println(crashStep);
    }
    Serial.print(F("[DBG] Free Heap      : ")); Serial.println(ESP.getFreeHeap());
    Serial.print(F("[DBG] Free ContStack : ")); Serial.println(ESP.getFreeContStack());
    Serial.flush();
  }

  Serial.println(F("SETUP START"));
  Serial.println();

  dbgStep(1, "EEPROM+Settings init");
  logger.SetBufferSize(40);

  logger.Clear();
  logger.println(F("***CLEARLOG***"));

  SetDebugMode(DEBUG);

  Settings *pSettings = new Settings();
  if (!pSettings) {
    logger.println(F("FATAL: Settings allocation failed"));
    delay(1000);
    ESP.restart();
    return;
  }
  pSettings->Read(&logger);
  Settings &settings = *pSettings;
  DebugHelper::setEnabled(settings.GetBool("debug"));
  LoadRadioSettings(settings);

  pinMode(D7, INPUT_PULLUP);
  delay(10);
  if (!digitalRead(D7)) {
    USE_WIFI = false;
    logger.println(F("D7=LOW: WiFi deaktiviert per Jumper"));
  }
  pinMode(D7, OUTPUT);
  digitalWrite(D7, HIGH);

  if (!USE_WIFI) {
    logger.Disable();
    esp.Blink(20);
  }

  logger.print(PROGNAME);
  logger.print(F(" V"));
  logger.println(PROGVERS);
  logger.print(F("Free heap: "));
  logger.print(ESP.getFreeHeap());
  logger.print(F(" Flash size: "));
  logger.print(ESP.getFlashChipSizeByChipId());
  logger.print(F(" Core: "));
  logger.print(ESP.getCoreVersion());
  logger.print(F(" SDK: "));
  logger.println(ESP.getSdkVersion());
  logger.print(F("Reset: "));
  logger.println(ESP.getResetReason());
  logger.println(ESP.getResetInfo());

  ownSensors.SetLogItemCallback([](String logItem) {
    logger.println(logItem, Logger::LogType::ONLYSYS);
  });
  ownSensors.SetID(settings.GetByte("ISID", 0));

  useSerialBridge  = settings.GetInt("SerialBridgePort",  0) > 0;
  useSerialBridge2 = settings.GetInt("SerialBridge2Port", 0) > 0;

  unsigned long i2cClock = 400000ul;

  SPI.begin();

  dbgStep(2, "I2C init");
  logger.print(F("Starting I2C with "));
  logger.print(String(i2cClock / 1000));
  logger.println(F(" kHz"));
  Wire.begin();
  Wire.setClock(i2cClock);
  Wire.setClockStretchLimit(1000);

  stateManager.Begin(PROGVERS, settings.Get("KVIdentity", String(ESP.getChipId())));

  dataPort1.SetConnectCallback([](bool isConnected) {
    dataPort1Connected = isConnected;
    if (display.IsConnected()) display.SetFhemFlag(isConnected);
  });
  dataPort2.SetConnectCallback([](bool isConnected) {
    dataPort2Connected = isConnected;
    if (display.IsConnected()) display.SetFhemFlag(isConnected);
  });
  dataPort3.SetConnectCallback([](bool isConnected) {
    dataPort3Connected = isConnected;
    if (display.IsConnected()) display.SetFhemFlag(isConnected);
  });
  serialBridge.SetConnectCallback([](bool isConnected) {
    bridge1Connected = isConnected;
    if (display.IsConnected()) display.SetAddonFlag(isConnected);
  });
  serialBridge2.SetConnectCallback([](bool isConnected) {
    bridge3Connected = isConnected;
    if (display.IsConnected()) display.SetAddonFlag(isConnected);
  });

  int displayStartMode = -3;
  String dsmSetting = settings.Get("oledStart", "on");
  if      (dsmSetting == "on")  displayStartMode = -1;
  else if (dsmSetting == "off") displayStartMode =  0;
  else                          displayStartMode = settings.GetInt("oledStart", 1);

  if (display.Begin(&stateManager, displayStartMode,
      settings.GetBool("oled13", false) ? OLED::Controllers::SH1106 : OLED::Controllers::SSD1306)) {
    logger.println(F("OLED found"));
    delay(500);
  }

  delay(250);
  sc16is750.Begin(57600, false);
  if (sc16is750.IsConnected()) {
    logger.println(F("SC16IS750 (0x90) found"));
    if (!useSerialBridge) {
      subProcessor.SetLogItemCallback([](String logItem, bool newLine) {
        if (newLine) logger.println(logItem); else logger.print(logItem);
      });
      subProcessor.SetProgressCallback([](byte action, unsigned long currentValue, unsigned long maxValue, String message) {
        HandleProgressRequest(action, currentValue, maxValue, message);
      });
      logger.println(F("SubProcessor vorgemerkt"));
    }
    serialBridge.SetLogItemCallback([](String logItem, bool newLine) {
      if (newLine) logger.println(logItem); else logger.print(logItem);
    });
  }

  if (sc16is750.IsConnected()) {
    sc16is750.PinMode(0, OUTPUT);
    sc16is750.DigitalWrite(0, HIGH);
    sc16is750.PinMode(1, OUTPUT);
    sc16is750.DigitalWrite(1, HIGH);
    alarm.Begin();
  }

  sc16is750_2.Begin(57600, false);
  if (sc16is750_2.IsConnected()) {
    logger.println(F("SC16IS750 (0x92) found"));
    if (!useSerialBridge2) {
      subProcessor2.SetLogItemCallback([](String logItem, bool newLine) {
        if (newLine) logger.println(logItem); else logger.print(logItem);
      });
      subProcessor2.SetProgressCallback([](byte action, unsigned long currentValue, unsigned long maxValue, String message) {
        HandleProgressRequest(action, currentValue, maxValue, message);
      });
    }
    serialBridge2.SetLogItemCallback([](String logItem, bool newLine) {
      if (newLine) logger.println(logItem); else logger.print(logItem);
    });
  }

  rfms[0] = &rfm1;
  rfms[1] = &rfm2;
  rfms[2] = &rfm3;
  rfms[3] = &rfm4;
  rfms[4] = &rfm5;

  rfm1.Begin();
  logger.println(String(F("rfm1 connected: ")) + String(rfm1.IsConnected()));
  rfm2.Begin();
  logger.println(String(F("rfm2 connected: ")) + String(rfm2.IsConnected()));
  rfm3.Begin();
  logger.println(String(F("rfm3 connected: ")) + String(rfm3.IsConnected()));
  if (sc16is750.IsConnected()) {
    rfm4.Begin();
    rfm5.Begin();
  }

  ownSensors.TryInitialize(!rfm3.IsConnected(), !rfm2.IsConnected() && !rfm3.IsConnected(), settings.GetBool("PRD", false));

  int altitude = settings.GetInt("Altitude", 0);
  logger.println(String(F("Configured altitude: ")) + String(altitude));
  ownSensors.SetAltitudeAboveSeaLevel(altitude);
  ownSensors.SetCorrections(settings.Get("CorrT", "0"), settings.Get("CorrH", "0"));

  if (ownSensors.HasBMP180()) logger.println(F("BMP180 found"));
  if (ownSensors.HasBMP280()) logger.println(F("BMP280 found"));
  if (ownSensors.HasBME280()) logger.println(F("BME280 found"));
  if (ownSensors.HasBME680()) logger.println(F("BME680 found"));
  if (ownSensors.HasDHT22())  logger.println(F("DHT22 found"));
  if (ownSensors.HasLM75())   logger.println(F("LM75 found"));
  if (ownSensors.HasSHT75())  logger.println(F("SHT75 found"));
  if (ownSensors.HasBH1750()) logger.println(F("BH1750 found"));

  KVINTERVAL = settings.GetInt("KVInterval", KVINTERVAL);
  OSINTERVAL = settings.GetInt("ISIV", OSINTERVAL) * 1000;

  if (settings.Get("Flags", "").indexOf("NO_FRONTEND_LOG") != -1) {
    logger.Disable();
  }

  esp.EnableLED(ENABLE_ACTIVITY_LED);
  lastToggleR1 = millis();
  lastToggleR2 = millis();

  esp.Blink(5, true);

  accessPoint.SetLogItemCallback([](String logItem) {
    logger.println(String(F("AccessPoint: ")) + logItem);
  });

  if (settings.Get("Flags", "").indexOf("LOG.PCA301") != -1) {
    pca301Logging = true;
  }

  if (digitalPorts.Begin(
      [](String data)    { Dispatch(data); },
      [](String command) { CommandHandler(command); },
      settings)) {
    logger.println(F("MCP23008 found"));
  }

  dbgStep(3, "Searching RFMs and Sensors");
  logger.println(F("Searching RFMs and Sensors"));

  auto parseDataRateWithDefault = [](const String &s, unsigned long def) -> unsigned long {
    if (s == "17.241") return 17241ul;
    if (s == "9.579")  return  9579ul;
    if (s == "8.842")  return  8842ul;
    if (s == "6.631")  return  6631ul;
    if (s == "4.800")  return  4800ul;
    if (s == "20.000") return 20000ul;   // EC3000
    return def;
  };

  static const unsigned long drDefaults[5] = { 17241ul, 9579ul, 8842ul, 17241ul, 17241ul };
  // automatic frequency correction for EC3000 (must be set before the radios are initialized)
  RFMxx::EC3000Afc = settings.GetBool("ec3000Afc", false);

  for (byte i = 0; i < 5; i++) {
    if (!g_radio[i].enabled) {
      if (rfms[i]->IsConnected()) {
        rfms[i]->EnableReceiver(false);
        logger.println(String(F("Radio #")) + String(i + 1) + F(" deaktiviert (Settings)"));
      }
      continue;
    }
    unsigned long dr   = parseDataRateWithDefault(g_radio[i].fixedDataRate, drDefaults[i]);
    long          freq = g_radio[i].freqKHz;
    CheckRFM(i + 1, rfms[i], dr, &settings, freq);
    if (g_radio[i].mode == 2 && rfms[i]->IsConnected() && rfms[i]->GetRadioType() == RFMxx::RadioType::RFM69CW) {
      // PCA301 like the FHEM command <radio>,<freq>,<interval>i
      unsigned long pcaData[3] = { (unsigned long)(i + 1), (unsigned long)(freq > 0 ? freq : 868950),
                                   g_radio[i].pcaIntervalS > 0 ? g_radio[i].pcaIntervalS : 60 };
      HandleCommandI(pcaData, 3);
      logger.println(String(F("Radio #")) + String(i + 1) + F(": PCA301"));
    }
    else if (g_radio[i].mode == 1 && rfms[i]->IsConnected()) {
      logger.println(String(F("Radio #")) + String(i + 1) + F(": EC3000"));
    }
  }

  for (byte i = 0; i < 5; i++) {
    rfms[i]->ToggleMode     = g_radio[i].enabled ? g_radio[i].toggleMask      : 0;
    rfms[i]->ToggleInterval = g_radio[i].enabled ? g_radio[i].toggleIntervalS : 0;
  }

  // DATA_RATE globale Variablen mit radio-spezifischen Defaults
  DATA_RATE_R1 = g_radio[0].enabled ? parseDataRateWithDefault(g_radio[0].fixedDataRate, drDefaults[0]) : drDefaults[0];
  DATA_RATE_R2 = g_radio[1].enabled ? parseDataRateWithDefault(g_radio[1].fixedDataRate, drDefaults[1]) : drDefaults[1];
  DATA_RATE_R3 = g_radio[2].enabled ? parseDataRateWithDefault(g_radio[2].fixedDataRate, drDefaults[2]) : drDefaults[2];
  DATA_RATE_R4 = g_radio[3].enabled ? parseDataRateWithDefault(g_radio[3].fixedDataRate, drDefaults[3]) : drDefaults[3];
  DATA_RATE_R5 = g_radio[4].enabled ? parseDataRateWithDefault(g_radio[4].fixedDataRate, drDefaults[4]) : drDefaults[4];

  // Start wifi
  if (USE_WIFI) {
    int startupDelay = settings.GetInt("StartupDelay", 0);
    if (startupDelay > 0) {
      logger.println(String(F("Startup delay: ")) + String(startupDelay) + F(" seconds"));
      for (int _sd = 0; _sd < startupDelay * 2; _sd++) { delay(500); ESP.wdtFeed(); yield(); }
    }
    logger.println(F("Starting wifi"));
    dbgStep(5, "vor StartWifi()");
    frontend = new WebFrontend(FRONTEND_PORT);
    dbgStep(6, "WebFrontend alloziert, rufe StartWifi()");
    bool wifiConnected = StartWifi(settings);
    dbgStep(7, "StartWifi() zurueckgekehrt");

    if (wifiConnected) {
      frontend->SetPassword(settings.Get("frontPass", ""));
      {                                     // setup page hides cards of hardware that was not found
        uint16_t hw = 0;
        for (byte i = 0; i < 5; i++) if (rfms[i]->IsConnected()) hw |= 1 << (HW_RADIO1 + i);
        for (byte i = 0; i < 5; i++) if (rfms[i]->IsConnected() && rfms[i]->GetRadioType() == RFMxx::RFM95W) hw |= 1 << HW_RFM95;
        if (ownSensors.HasBMP180() || ownSensors.HasBMP280() || ownSensors.HasBME280() || ownSensors.HasBME680() ||
            ownSensors.HasDHT22() || ownSensors.HasLM75() || ownSensors.HasSHT75() || ownSensors.HasBH1750()) hw |= 1 << HW_SENSORS;
        if (digitalPorts.IsConnected()) hw |= 1 << HW_MCP;
        if (display.IsConnected()) hw |= 1 << HW_OLED;
        frontend->SetHardwareMask(hw);
      }
      frontend->Begin(&stateManager, &logger);
      frontend->SetCommandCallback([](String command) {
        HandleCommandString(command);
      });
      frontend->SetHardwareCallback([]() -> String {
        HardwarePageBuilder hpb;
        return hpb.Build(&rfm1, &rfm2, &rfm3, &rfm4, &rfm5,
                         &ownSensors, &sc16is750, &sc16is750_2,
                         &digitalPorts, &display,
                         &dataPort1, &dataPort2, &dataPort3,
                         &serialBridge, &serialBridge2,
                         &softSerialBridge,
                         &analogPort, &nextion);
      });

      if (sc16is750.IsConnected() && !useSerialBridge) {
        subProcessor.Begin(frontend->WebServer());
        subProcessor.Reset();
      }
      if (sc16is750_2.IsConnected() && !useSerialBridge2) {
        subProcessor2.Begin(frontend->WebServer());
        subProcessor2.Reset();
      }

      logger.println(F("Starting OTA"));
      ota.Begin(frontend->WebServer(), settings.Get("frontPass", ""));
      frontend->WebServer()->on("/api/data", HTTP_GET, []() {
        HandleApiData(frontend->WebServer());
      });
      frontend->WebServer()->on("/api/lacrosse/battery", HTTP_POST, []() {
        if (frontend->IsAuthentified()) {
          HandleBatteryChange(frontend->WebServer());
        }
      });
      frontend->WebServer()->on("/api/lacrosse/remove", HTTP_POST, []() {
        if (frontend->IsAuthentified()) {
          HandleLaCrosseRemove(frontend->WebServer());
        }
      });
      frontend->WebServer()->on("/api/name", HTTP_POST, []() {
        if (frontend->IsAuthentified()) {
          HandleNameChange(frontend->WebServer());
        }
      });

      uint16_t p1 = settings.GetInt("DataPort1", 81);
      uint16_t p2 = settings.GetInt("DataPort2", 0);
      uint16_t p3 = settings.GetInt("DataPort3", 0);
      if (p1 > 0) {
        logger.print(F("Starting data port 1 on ")); logger.println(p1);
        dataPort1.Begin(p1);
        dataPort1.SetLogItemCallback([](String logItem) { logger.println(logItem); });
      }
      if (p2 > 0) {
        logger.print(F("Starting data port 2 on ")); logger.println(p2);
        dataPort2.Begin(p2);
        dataPort2.SetLogItemCallback([](String logItem) { logger.println(logItem); });
      }
      if (p3 > 0) {
        logger.print(F("Starting data port 3 on ")); logger.println(p3);
        dataPort3.Begin(p3);
        dataPort3.SetLogItemCallback([](String logItem) { logger.println(logItem); });
      }

      if (useSerialBridge && sc16is750.IsConnected()) {
        int sbPort = settings.GetInt("SerialBridgePort", 0);
        unsigned long sbBaud = settings.GetUnsignedLong("SerialBridgeBaud", 57600ul);
        if (sbPort > 0 && sbBaud > 0) {
          serialBridge.SetProgressCallback([](byte action, unsigned long cur, unsigned long max, String msg) {
            HandleProgressRequest(action, cur, max, msg);
          });
          logger.println(String(F("Starting serial bridge on port ")) + String(sbPort) + F(" with ") + sbBaud + F(" baud"));
          serialBridge.Begin(sbPort, frontend->WebServer());
          serialBridge.SetBaudrate(sbBaud);
        }
      }
      if (useSerialBridge2 && sc16is750_2.IsConnected()) {
        int sbPort = settings.GetInt("SerialBridge2Port", 0);
        unsigned long sbBaud = settings.GetUnsignedLong("SerialBridge2Baud", 57600ul);
        if (sbPort > 0 && sbBaud > 0) {
          serialBridge2.SetProgressCallback([](byte action, unsigned long cur, unsigned long max, String msg) {
            HandleProgressRequest(action, cur, max, msg);
          });
          logger.println(String(F("Starting serial bridge 2 on port ")) + String(sbPort) + F(" with ") + sbBaud + F(" baud"));
          serialBridge2.Begin(sbPort, frontend->WebServer());
          serialBridge2.SetBaudrate(sbBaud);
        }
      }

      {
        int softSerialBridgePort = settings.GetInt("SSBridgePort", 0);
        if (!rfm2.IsConnected() && !rfm3.IsConnected() && !ownSensors.HasSHT75() && softSerialBridgePort > 0) {
          unsigned long softSerialBridgeBaud = settings.GetUnsignedLong("SSBridgeBaud", 57600);

          softSerialBridge.SetProgressCallback([](byte action, unsigned long currentValue, unsigned long maxValue, String message) {
            HandleProgressRequest(action, currentValue, maxValue, message);
          });
          softSerialBridge.SetConnectCallback([](bool isConnected) {
            bridge2Connected = isConnected;
            if (display.IsConnected()) display.SetAddonFlag(isConnected);
            logger.println(String(F("SoftSerialBridge Connect: ")) + String(isConnected));
          });

          logger.println(String(F("Soft serial bridge port:")) + String(softSerialBridgePort) + F(" baud:") + softSerialBridgeBaud);
          softSerialBridge.Begin(softSerialBridgePort, softSerialBridgeBaud, frontend->WebServer());

          if (settings.GetBool("IsNextion", false)) {
            nextion.SetProgressCallback([](byte action, unsigned long currentValue, unsigned long maxValue, String message) {
              HandleProgressRequest(action, currentValue, maxValue, message);
            });
            if (nextion.Begin(frontend->WebServer(), softSerialBridge.GetSoftSerial(), softSerialBridgeBaud,
                              settings.GetBool("AddUnits", false), settings.GetBool("PRD", false))) {
              logger.println(F("Nextion initialized"));
            }
          }
        }
      }

    } else {
      logger.println(F("Kein WLAN nach Portal-Timeout - fahre ohne WiFi fort"));
      USE_WIFI = 0;
    }

    if (WiFi.status() == WL_CONNECTED) {
      configTime(MY_TZ, MY_NTP_SERVER);
      logger.println(F("NTP konfiguriert, warte auf Synchronisation..."));
      time_t t = 0;
      for (int i = 0; i < 20 && t < 100000; i++) { delay(500); ESP.wdtFeed(); yield(); t = time(nullptr); }
      logger.println(F("NTP sync: ") + getLocalTimeString());
    }
  } else {
    WiFi.mode(WiFiMode::WIFI_OFF);
  }

  if (settings.GetBool("SendAnalog")) {
    analogPort.TryInitialize(settings.GetInt("UAnalog1023", 1000));
  }

  if (display.IsConnected()) {
    display.Command("mode=s");
    ownSensors.Measure();
    lastSensorMeasurement = millis();
    display.Handle(ownSensors.GetDataFrame(), stateManager.GetFramesPerMinute(), stateManager.GetVersion(),
                   WiFi.RSSI(), WiFi.status() == WL_CONNECTED);
    String oledMode = settings.Get("oledMode", "");
    if (oledMode.length() > 0) display.Command("mode=" + oledMode);
  }

  if (nextion.IsConnected()) {
    delay(1000);
    nextion.SendCommand("page LGW#main");
  }

  if (!rfm2.IsConnected() && !ownSensors.HasSHT75() && !softSerialBridge.IsEnabled()) {
    pinMode(D4, OUTPUT);
    digitalWrite(D4, HIGH);
  }

  watchdog.Begin([](String message) {
    Dispatch(message);
  });

  FirmwareInfo::CheckAtBoot(settings, PROGVERS);
  ec3000NamesSetting = settings.Get("ec3000Names", "");
  ec3000OnlyKnownSetting = settings.GetBool("ec3000OnlyKnown", false);
  lacrosseNamesSetting = settings.Get("lacrosseNames", "");
  lacrosseNameTopics = settings.GetBool("lacrosseNameTopics", false);
  LoadLaCrosseMap(settings.Get("lacrosseMap", ""));

#ifdef USE_MQTT_Pubsub
  mqttEnabled = IsMqttConfigured(settings);

  if (mqttEnabled) {
    strcpy(mqtt_server, settings.Get("serverIpMqtt", "").c_str());
    mqtt_port = atoi(settings.Get("serverPortMqtt", "1883").c_str());
    strcpy(mqtt_user, settings.Get("mqttUser", "").c_str());
    strcpy(mqtt_password, settings.Get("mqttPass", "").c_str());
    secBetweenPublish = atoi(settings.Get("pubInt", "20").c_str());
    mqttTopicBaseGW = settings.Get("topic", "esp8266_lacrossegateway");
    haDiscovery = settings.GetBool("haDiscovery", true);
    gatewayName = settings.Get("HostName", "LaCrosseGateway");

    logger.println(F("MQTT aktiviert: ") + String(mqtt_server) + F(":") + String(mqtt_port)
      + F(" Interval:") + String(secBetweenPublish) + F(" Topic:") + mqttTopicBaseGW);

    client.setServer(mqtt_server, mqtt_port);
    client.setCallback(callback);
    delay(500);

    if (WiFi.status() == WL_CONNECTED) {
      reconnectMqtt();
    }
  } else {
    logger.println(F("MQTT deaktiviert: kein Server oder Topic konfiguriert"));
  }
#endif

  // start commands from the setup (like the FHEM attribute initCommands), e.g. "20000#3r 3,868950,60i"
  {
    String initCommands = settings.Get(F("initCommands"), "");
    initCommands.trim();
    if (initCommands.length() > 0) {
      logger.println(String(F("Start commands: ")) + initCommands);
      for (unsigned int i = 0; i < initCommands.length(); i++) {
        HandleSerialPort(initCommands[i]);
      }
      HandleSerialPort(' ');
    }
  }

  delay(1000);
  logger.println(F("Sending init String to FHEM"));
  HandleCommandV();

  logger.println(F("Setup completely done"));
  // the settings are only needed during setup: free the heap they hold (several KB)
  delete pSettings;
  pSettings = nullptr;
  ESP.wdtEnable(WDTO_8S);
  logger.SetBufferSize(10);
}

byte HandleDataReception() {
  byte receivedPackets = 0;
  for (int i = 0; i < 5; i++) {
    if (rfms[i]->IsConnected()) {
      rfms[i]->Receive();
      if (rfms[i]->PayloadIsReady() && HandleReceivedData(rfms[i]))
        receivedPackets++;
    }
  }
  return receivedPackets;
}

void HandleDataRate() {
  static unsigned long *lastToggles[5] = { &lastToggleR1, &lastToggleR2, &lastToggleR3, &lastToggleR4, &lastToggleR5 };
  static unsigned long *dataRates[5]   = { &DATA_RATE_R1, &DATA_RATE_R2, &DATA_RATE_R3, &DATA_RATE_R4, &DATA_RATE_R5 };
  for (int i = 0; i < 5; i++) {
    if (rfms[i]->IsConnected())
      HandleDataRateToggle(rfms[i], lastToggles[i], dataRates[i]);
  }
}


void loop(void) {
  static unsigned long timetry = 0;
  // A failed MQTT connect blocks the loop until the TCP/DNS timeout (several seconds) and no
  // radio data is received meanwhile, so the pause grows after each failure: 2, 4, 8 ... 60 s.
  static unsigned long mqttRetryDelay = 2000;
  String mqttTopic;

  if (serialPortFlasher.IsUploading()) {
    if (Serial.available()) {
      serialPortFlasher.Add(Serial.read());
    }
    serialPortFlasher.Handle();
  }
  else {

  stateManager.SetLoopStart();

#ifdef USE_MQTT_Pubsub
  if (mqttEnabled) {
    if ((WiFi.status() == WL_CONNECTED) && !client.connected() && (((millis() - timetry) > mqttRetryDelay) || !timetry)) {
      reconnectMqtt();
      timetry = millis();
      mqttRetryDelay = client.connected() ? 2000 : min(mqttRetryDelay * 2, 60000UL);
    } else if ((WiFi.status() != WL_CONNECTED) && (((millis() - timetry) > 5000) || !timetry)) {
      timetry = millis();
      mqttRetryDelay = 2000;
      logger.println(F("Wifi disconnected!"));
    }
    client.loop();
    HandleGatewayStatus();
  }
#endif

    if (Serial.available()) {
      HandleSerialPort(Serial.read());
    }

    ownSensors.Handle();
    if (millis() < lastSensorMeasurement)  lastSensorMeasurement  = 0;
    if (millis() < lastSensorTransmission) lastSensorTransmission = 0;

    if (millis() > lastSensorMeasurement + 10000) {
      ownSensors.Measure();
      lastSensorMeasurement = millis();
    }

    if (OSINTERVAL > 0) {
      if (millis() > lastSensorTransmission + OSINTERVAL) {
        String data = ownSensors.GetFhemDataString();

        if (WiFi.status() == WL_CONNECTED) {
          updateNetworkTime();
        }

        WSBase::Frame actOwnData;
        actOwnData = ownSensors.GetDataFrame();
        logger.print(F("Current Temperature: "));
        logger.println(actOwnData.Temperature);
        logger.print(F("Current Humidity: "));
        logger.println(actOwnData.Humidity);

        if (mqttEnabled && client.connected() && (WiFi.status() == WL_CONNECTED)) {
          logger.println(F("Publishing sensor data..."));

          ltoa(WiFi.RSSI(), bufData, 10);
          mqttTopic = mqttTopicBaseGW + "/rssi";
          mqttTopic.toCharArray(bufTopic, 100);
          client.publish(bufTopic, bufData);

          sprintf(bufData, "%f", actOwnData.Temperature);
          mqttTopic = mqttTopicBaseGW + "/temp";
          mqttTopic.toCharArray(bufTopic, 100);
          client.publish(bufTopic, bufData);

          itoa(actOwnData.Humidity, bufData, 10);
          mqttTopic = mqttTopicBaseGW + "/hum";
          mqttTopic.toCharArray(bufTopic, 100);
          client.publish(bufTopic, bufData);

          String timeNowLocal = getLocalTimeString();
          mqttTopic = mqttTopicBaseGW + "/timeStamp";
          mqttTopic.toCharArray(bufTopic, 100);
          timeNowLocal.toCharArray(bufData, 30);
          client.publish(bufTopic, bufData);

        } else {
          logger.println(F("MQTT unconnected and or Wifi unconnected - skip to publish!"));
        }

        if (data.length() > 0) {
          Dispatch(data);
        }
        lastSensorTransmission = millis();
      }
    }

    byte receivedPackets = HandleDataReception();

    if (Pca301Active()) {
      pca301->Handle();
    }

    stateManager.Handle(receivedPackets);
    if (KVINTERVAL > 1) {
      String kvData = stateManager.GetKVP(KVINTERVAL);
      if (kvData.length() > 0) {
        Dispatch(kvData);
      }
    }

    HandleDataRate();

    if (USE_WIFI && frontend != nullptr) {
      frontend->Handle();
      accessPoint.Handle();
      dataPort1.Handle(CommandHandler);
      dataPort2.Handle(CommandHandler);
      dataPort3.Handle(CommandHandler);
    }

    if (WiFi.status() == WL_CONNECTED) {
      ota.Handle();
    }

    if (sc16is750.IsConnected()) {
      alarm.Handle();
    }

    if (digitalPorts.IsConnected()) {
      digitalPorts.Handle();
    }

    if (sc16is750.IsConnected()) {
      if (useSerialBridge) {
        serialBridge.Handle();
      }
      if (!useSerialBridge) {
        String subData = subProcessor.Handle();
        if (subData.length() > 0) {
          Dispatch("OK VALUES " + subData.substring(3));
        }
      }
    }

    if (sc16is750_2.IsConnected()) {
      if (useSerialBridge2) {
        serialBridge2.Handle();
      }
      if (!useSerialBridge2) {
        String subData = subProcessor2.Handle();
        if (subData.length() > 0) {
          Dispatch("OK VALUES " + subData.substring(3));
        }
      }
    }

    if (softSerialBridge.IsEnabled()) {
      softSerialBridge.Handle();
    }

    WSBase::Frame frame = ownSensors.GetDataFrame();

    if (nextion.IsConnected()) {
      nextion.Handle(frame, &stateManager, WiFi.RSSI(),
                     dataPort1Connected || dataPort2Connected || dataPort3Connected,
                     bridge1Connected, bridge2Connected);
    }

    if (display.IsConnected()) {
      display.Handle(frame, stateManager.GetFramesPerMinute(), stateManager.GetVersion(),
                     WiFi.RSSI(), WiFi.status() == WL_CONNECTED);
    }

    watchdog.Handle();

    String analogData;
    if (analogPort.IsEnabled()) {
      analogData = analogPort.GetFhemDataString();
    }
    if (analogPort.IsEnabled() && analogData.length() > 0) {
      Dispatch(analogData);
    }

    stateManager.SetLoopEnd();

    if (!logIsCleared && millis() > 60000) {
      logIsCleared = true;
      logger.Clear();
    }

  }
}