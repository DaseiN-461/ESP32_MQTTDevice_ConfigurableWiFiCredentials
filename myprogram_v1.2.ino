#include "wifi_defines.h"
#include "wifi_credentials.h"
#include "wifi_dynamicParams.h"
#include "airSensor_defines.h"


#define pin_relay_1 21
#define pin_relay_2 19
#define pin_relay_3 18
#define pin_relay_4 5

#define LOCAL_DEBUG       true  //false

#include "Adafruit_MQTT.h"                //https://github.com/adafruit/Adafruit_MQTT_Library
#include "Adafruit_MQTT_Client.h"         //https://github.com/adafruit/Adafruit_MQTT_Library
const char* mqtt_server = "172.20.10.2";
// Create a WiFiClient class to connect to the MQTT server
WiFiClient *client                    = NULL;

Adafruit_MQTT_Client    *mqtt         = NULL;

#if AIR_SENSOR_ENABLE
  Adafruit_MQTT_Publish   *mqtt_pub_HUM  = NULL;
  Adafruit_MQTT_Publish   *mqtt_pub_TMP  = NULL;
  Adafruit_MQTT_Publish   *mqtt_pub_DEW  = NULL;
#endif

Adafruit_MQTT_Subscribe *mqtt_sub_R1  = NULL;
Adafruit_MQTT_Subscribe *mqtt_sub_R2  = NULL;
Adafruit_MQTT_Subscribe *mqtt_sub_R3  = NULL;
Adafruit_MQTT_Subscribe *mqtt_sub_R4  = NULL;



ESP_WiFiManager_Lite* ESP_WiFiManager;


void heartBeatPrint()
{
  static int num = 1;

  if (WiFi.status() == WL_CONNECTED)
    Serial.print("H");        // H means connected to WiFi
  else
  {
    if (ESP_WiFiManager->isConfigMode())
      Serial.print("C");        // C means in Config Mode
    else
      Serial.print("F");        // F means not connected to WiFi  
  }

  if (num == 40)
  {
    Serial.println();
    num = 1;
  }
  else if (num++ % 5 == 0)
  {
    Serial.print(" ");
  }
}

void publishMQTT()
{
  HUM_read();
  MQTT_connect();
  if (AIR_SENSOR_ENABLE){
          
          if (mqtt_pub_HUM->publish(HUM))
          {             
                  Serial.println(F("[T]HUM"));        // T means publishing OK
          }
          else
          {
                  Serial.println(F("[F]HUM"));        // F means publishing failure
          }
          if (mqtt_pub_TMP->publish(TMP))
          {             
                  Serial.println(F("[T]TEMP"));        // T means publishing OK
          }
          else
          {
                  Serial.println(F("[F]TEMP"));        // F means publishing failure
          }
          if (mqtt_pub_DEW->publish(DEW))
          {             
                  Serial.println(F("[T]DEW"));        // T means publishing OK
          }
          else
          {
                  Serial.println(F("[F]DEW"));        // F means publishing failure
          }
          
  }
 
  
}

void subscribeMQTT()
{
  Adafruit_MQTT_Subscribe *subscription;

  MQTT_connect();

  while ((subscription = mqtt->readSubscription(5000)))
  {
    ////////////////////////////////////////////////////////////////////////////////////////
    if (subscription == mqtt_sub_R1)
    {
      Serial.print(F("\n[CH1] Got: "));
      Serial.println((char *)mqtt_sub_R1->lastread);

      if (!strcmp((char*) mqtt_sub_R1->lastread, "ON"))
      {
        digitalWrite(pin_relay_1, HIGH);
      }
      else
      {
        digitalWrite(pin_relay_1, LOW);
      }
    }
    ////////////////////////////////////////////////////////////////////////////////////////
    if (subscription == mqtt_sub_R2)
    {
      Serial.print(F("\n[CH2] Got: "));
      Serial.println((char *)mqtt_sub_R2->lastread);

      if (!strcmp((char*) mqtt_sub_R2->lastread, "ON"))
      {
        digitalWrite(pin_relay_2, HIGH);
      }
      else
      {
        digitalWrite(pin_relay_2, LOW);
      }
    }
    ////////////////////////////////////////////////////////////////////////////////////////
    if (subscription == mqtt_sub_R3)
    {
      Serial.print(F("\n[CH3] Got: "));
      Serial.println((char *)mqtt_sub_R3->lastread);

      if (!strcmp((char*) mqtt_sub_R3->lastread, "ON"))
      {
        digitalWrite(pin_relay_3, HIGH);
      }
      else
      {
        digitalWrite(pin_relay_3, LOW);
      }
    }
    ////////////////////////////////////////////////////////////////////////////////////////
    if (subscription == mqtt_sub_R4)
    {
      Serial.print(F("\n[CH4] Got: "));
      Serial.println((char *)mqtt_sub_R4->lastread);

      if (!strcmp((char*) mqtt_sub_R4->lastread, "ON"))
      {
        digitalWrite(pin_relay_4, HIGH);
      }
      else
      {
        digitalWrite(pin_relay_4, LOW);
      }
    }
    ////////////////////////////////////////////////////////////////////////////////////////
  }
}


void check_status()
{
  static unsigned long checkstatus_timeout = 0;

  //KH
#define HEARTBEAT_INTERVAL    5000L
  // Print WiFi hearbeat, Publish MQTT Topic every HEARTBEAT_INTERVAL (5) seconds.
  if ((millis() > checkstatus_timeout) || (checkstatus_timeout == 0))
  {
    if (WiFi.status() == WL_CONNECTED)
    {
      // MQTT related jobs
      publishMQTT();
      subscribeMQTT();
    }

    heartBeatPrint();
    checkstatus_timeout = millis() + HEARTBEAT_INTERVAL;
  }
}


void deleteOldInstances()
{
  // Delete previous instances
  if (mqtt)
  {
    delete mqtt;
    mqtt = NULL;
    Serial.println(F("Deleting old MQTT object"));
  }

  if (mqtt_pub_TMP)
  {
    delete mqtt_pub_TMP;
    mqtt_pub_TMP = NULL;
    Serial.println(F("Deleting old Temperature object"));
  }
}

#define USE_GLOBAL_TOPIC    true

#if USE_GLOBAL_TOPIC
  String completePubTopic;
  String TEMP_TOPIC;
  String HUM_TOPIC;
  String DEW_TOPIC;

  
  String completeSubTopic;
  String RELAY_1_TOPIC;
  String RELAY_2_TOPIC;
  String RELAY_3_TOPIC;
  String RELAY_4_TOPIC;
#endif

void createNewInstances()
{
  if (!client)
  {
    client = new WiFiClient;

    if (client)
    {
      Serial.println(F("\nCreating new WiFi client object OK"));
    }
    else
      Serial.println(F("\nCreating new WiFi client object failed"));
  }

  // Create new instances from new data
  if (!mqtt)
  {
    // Setup the MQTT client class by passing in the WiFi client and MQTT server and login details.
    mqtt = new Adafruit_MQTT_Client(client, AIO_SERVER, atoi(AIO_SERVERPORT));

    if (mqtt)
    {
      Serial.println(F("Creating new MQTT object OK"));
      Serial.print(F("AIO_SERVER = ")); Serial.print(AIO_SERVER); Serial.print(F(", AIO_SERVERPORT = ")); Serial.println(AIO_SERVERPORT);
      Serial.print(F("AIO_DEVICENAME = ")); Serial.print(AIO_DEVICENAME);
    }
    else
      Serial.println(F("Creating new MQTT object failed"));
  }

  if (!mqtt_pub_TMP)
  {
#if USE_GLOBAL_TOPIC
    completePubTopic = String(AIO_DEVICENAME);
    TEMP_TOPIC = String(AIO_DEVICENAME) + String("/TEMP");
    HUM_TOPIC = String(AIO_DEVICENAME) + String("/HUM");
    DEW_TOPIC = String(AIO_DEVICENAME) + String("/DEW");
   
#else
    // Must be static or global
    static String completePubTopic = String(AIO_DEVICENAME);
    static String TEMP_TOPIC = String(AIO_DEVICENAME) + String("/TEMP");
    static String HUM_TOPIC = String(AIO_DEVICENAME) + String("/HUM");
    static String DEW_TOPIC = String(AIO_DEVICENAME) + String("/DEW");
#endif

    mqtt_pub_TMP = new Adafruit_MQTT_Publish(mqtt, TEMP_TOPIC.c_str());
    mqtt_pub_HUM = new Adafruit_MQTT_Publish(mqtt, HUM_TOPIC.c_str());
    mqtt_pub_DEW = new Adafruit_MQTT_Publish(mqtt, DEW_TOPIC.c_str());

    Serial.print(F("Creating new MQTT_Pub_Topic, Temperature = ")); Serial.println(TEMP_TOPIC);
    Serial.print(F("Creating new MQTT_Pub_Topic, Humidity = ")); Serial.println(HUM_TOPIC);
    Serial.print(F("Creating new MQTT_Pub_Topic, DEW = ")); Serial.println(DEW_TOPIC);

    if (mqtt_pub_TMP)
    {
      Serial.println(F("Creating new Air sensor object OK"));
      Serial.print(F("air sensor MQTT_Pub_Topic = ")); Serial.println(completePubTopic);
    }
    else
      Serial.println(F("Creating new air sensor object failed"));
  }

  if (!mqtt_sub_R1 or !mqtt_sub_R2 or !mqtt_sub_R3 or !mqtt_sub_R4)
  {
#if USE_GLOBAL_TOPIC
    completeSubTopic = String(AIO_DEVICENAME);
    RELAY_1_TOPIC = completeSubTopic + String("/CH1");
    RELAY_2_TOPIC = completeSubTopic + String("/CH2");
    RELAY_3_TOPIC = completeSubTopic + String("/CH3");
    RELAY_4_TOPIC = completeSubTopic + String("/CH4");
#else
    // Must be static or global
    static String completeSubTopic = String(AIO_DEVICENAME);

    static String RELAY_1_TOPIC = completeSubTopic + String("/CH1");
    static String RELAY_2_TOPIC = completeSubTopic + String("/CH2");
    static String RELAY_3_TOPIC = completeSubTopic + String("/CH3");
    static String RELAY_4_TOPIC = completeSubTopic + String("/CH4");
#endif
    
    
    mqtt_sub_R1 = new Adafruit_MQTT_Subscribe(mqtt, RELAY_1_TOPIC.c_str());
    mqtt_sub_R2 = new Adafruit_MQTT_Subscribe(mqtt, RELAY_2_TOPIC.c_str());
    mqtt_sub_R3 = new Adafruit_MQTT_Subscribe(mqtt, RELAY_3_TOPIC.c_str());
    mqtt_sub_R4 = new Adafruit_MQTT_Subscribe(mqtt, RELAY_4_TOPIC.c_str());

    ///////////////////////
    Serial.print(F("Creating new SUB_TOPIC, CH1 = ")); Serial.println(RELAY_1_TOPIC);
    if (mqtt_sub_R1)
    {
      Serial.println(F("Creating new CH1 object OK"));
      Serial.print(F("CH1 SUB_TOPIC = ")); Serial.println(RELAY_1_TOPIC);

      mqtt->subscribe(mqtt_sub_R1);
    }
    else
      Serial.println(F("Creating new RELAY_1 object failed"));


    ///////////////////////
    Serial.print(F("Creating new SUB_TOPIC, CH2 = ")); Serial.println(RELAY_2_TOPIC);
    if (mqtt_sub_R2)
    {
      Serial.println(F("Creating new CH2 object OK"));
      Serial.print(F("CH2 SUB_TOPIC = ")); Serial.println(RELAY_2_TOPIC);

      mqtt->subscribe(mqtt_sub_R2);
    }
    else
      Serial.println(F("Creating new RELAY_2 object failed"));

    ///////////////////////
    Serial.print(F("Creating new SUB_TOPIC, CH3 = ")); Serial.println(RELAY_3_TOPIC);
    if (mqtt_sub_R3)
    {
      Serial.println(F("Creating new CH3 object OK"));
      Serial.print(F("CH3 SUB_TOPIC = ")); Serial.println(RELAY_3_TOPIC);

      mqtt->subscribe(mqtt_sub_R3);
    }
    else
      Serial.println(F("Creating new RELAY_3 object failed"));


    ///////////////////////
    Serial.print(F("Creating new SUB_TOPIC, CH4 = ")); Serial.println(RELAY_4_TOPIC);
    if (mqtt_sub_R4)
    {
      Serial.println(F("Creating new CH4 object OK"));
      Serial.print(F("CH4 SUB_TOPIC = ")); Serial.println(RELAY_4_TOPIC);

      mqtt->subscribe(mqtt_sub_R4);
    }
    else
      Serial.println(F("Creating new RELAY_4 object failed"));
      
  }
 
}

void MQTT_connect()
{
  int8_t ret;

  createNewInstances();

  // Return if already connected
  if (mqtt->connected())
  {
    return;
  }

#if LOCAL_DEBUG
  Serial.println(F("\nConnecting to WiFi MQTT (3 attempts)..."));
  Serial.println(WiFi.localIP());
#endif

  uint8_t attempt = 3;

  while ( (ret = mqtt->connect()) )
  {
    // connect will return 0 for connected
    Serial.println(mqtt->connectErrorString(ret));

#if LOCAL_DEBUG
    Serial.println(F("Another attemtpt to connect to MQTT in 5 seconds..."));
#endif

    mqtt->disconnect();
    delay(5000);  // wait 5 seconds
    attempt--;

    if (attempt == 0)
    {
      Serial.println(F("WiFi MQTT connection failed. Continuing with program..."));
      return;
    }
  }

#if LOCAL_DEBUG
  Serial.println(F("WiFi MQTT connection successful!"));
#endif
}

#if USING_CUSTOMS_STYLE
const char NewCustomsStyle[] PROGMEM = R"rawliteral(
<style>
  body {
    font-family: Arial, sans-serif;
    background-color: #f4f4f4;
    text-align: center;
    margin: 0;
    padding: 0;
  }

  h1 {
    color: #333;
    margin-top: 20px;
  }

  fieldset {
    border-radius: 0.5rem;
    margin: 10px auto;
    max-width: 400px;
    background: white;
    padding: 20px;
    box-shadow: 0 0 10px rgba(0,0,0,0.1);
  }

  div {
    margin-bottom: 15px;
    text-align: left;
  }

  label {
    font-weight: bold;
    display: block;
    margin-bottom: 5px;
  }

  input[type="text"],
  input[type="password"],
  input[type="number"] {
    width: 100%;
    padding: 10px;
    font-size: 1rem;
    box-sizing: border-box;
    border: 1px solid #ccc;
    border-radius: 4px;
  }

  button {
    background-color: #007BFF;
    color: white;
    border: none;
    font-size: 1rem;
    padding: 10px 20px;
    border-radius: 4px;
    cursor: pointer;
    width: 100%;
    margin-top: 10px;
  }

  button:hover {
    background-color: #0056b3;
  }
</style>
)rawliteral";
#endif

void setup() {
  // Debug console
  Serial.begin(115200);
  while (!Serial);
  Wire.begin(SDA_PIN, SCL_PIN);
  delay(1000);
  
  pinMode(pin_relay_1, OUTPUT);
  pinMode(pin_relay_2, OUTPUT);
  pinMode(pin_relay_3, OUTPUT);
  pinMode(pin_relay_4, OUTPUT);

  delay(200);

  Serial.print(F("\nStarting ESP_WiFi_MQTT using ")); Serial.print(FS_Name);
  Serial.print(F(" on ")); Serial.println(ARDUINO_BOARD);
  Serial.println(ESP_WIFI_MANAGER_LITE_VERSION);

#if USING_MRD  
  Serial.println(ESP_MULTI_RESET_DETECTOR_VERSION);
#else
  Serial.println(ESP_DOUBLE_RESET_DETECTOR_VERSION);
#endif

  ESP_WiFiManager = new ESP_WiFiManager_Lite();

  String AP_SSID = "CONFIG_DEVICE";
  String AP_PWD  = "PWD_DEVICE";
  
  // Set customized AP SSID and PWD
  ESP_WiFiManager->setConfigPortal(AP_SSID, AP_PWD);

  // Optional to change default AP IP(192.168.4.1) and channel(10)
  //ESP_WiFiManager->setConfigPortalIP(IPAddress(192, 168, 120, 1));
  ESP_WiFiManager->setConfigPortalChannel(0);

//#if USING_CUSTOMS_STYLE
  ESP_WiFiManager->setCustomsStyle(NewCustomsStyle);
//#endif

#if USING_CUSTOMS_HEAD_ELEMENT
  ESP_WiFiManager->setCustomsHeadElement(PSTR("<style>html{filter: invert(10%);}</style>"));
#endif

#if USING_CORS_FEATURE  
  ESP_WiFiManager->setCORSHeader(PSTR("Your Access-Control-Allow-Origin"));
#endif

  // Set customized DHCP HostName
  ESP_WiFiManager->begin(HOST_NAME);
  //Or use default Hostname "ESP-WiFi-XXXXXX"
  //ESP_WiFiManager->begin();
}


#if USE_DYNAMIC_PARAMETERS
void displayCredentials()
{
  Serial.println(F("\nYour stored Credentials :"));

  for (uint16_t i = 0; i < NUM_MENU_ITEMS; i++)
  {
    Serial.print(myMenuItems[i].displayName);
    Serial.print(F(" = "));
    Serial.println(myMenuItems[i].pdata);
  }
}

void displayCredentialsInLoop()
{
  static bool displayedCredentials = false;

  if (!displayedCredentials)
  {
    for (int i = 0; i < NUM_MENU_ITEMS; i++)
    {
      if (!strlen(myMenuItems[i].pdata))
      {
        break;
      }

      if ( i == (NUM_MENU_ITEMS - 1) )
      {
        displayedCredentials = true;
        displayCredentials();
      }
    }
  }
}

#endif



void loop() {
  ESP_WiFiManager->run();
  check_status();

#if USE_DYNAMIC_PARAMETERS
  displayCredentialsInLoop();
#endif
}
