#include <Arduino.h>

// based on
// https://github.com/schreibfaul1/ESP32-audioI2S/blob/master/examples/ESP32_A1S/ESP32_A1S.ino

// default some DAC
#ifndef DAC2USE_ES8388
#ifndef DAC2USE_AC101
#ifndef DAC2USE_MAX98357A
#ifndef DAC2USE_TLV320
#ifndef USE_ARDUINO_AUDIO_TOOLS
// #define DAC2USE_ES8388 1
// #define DAC2USE_AC101 1
#define DAC2USE_MAX98357A 1
// #define DAC2USE_TLV320
#endif
#endif
#endif
#endif
#endif

// #define USE_ETHERNET 1

#ifdef DAC2USE_AC101
#include "AC101.h" // https://github.com/Yveaux/AC101
#define DACNAME "AC101"
#endif
#ifdef DAC2USE_ES8388
#define DACNAME "ES8388"
#include "ES8388.h" // https://github.com/remisarrailh/es8388
#endif
#ifdef DAC2USE_MAX98357A
#define DACNAME "MAX98357A"
#define MAXVOLUME 21
#define MINVOLUME 0
// not special DAC commands available, fake it till you make it
#endif
#ifdef DAC2USE_TLV320
#define DACNAME "TLV320DAC3101"
#include <TLV320DAC3101.h>
TLV320DAC3101 dac;
tlv320_init_config_t cfg;
#endif

#ifndef MAXVOLUME
#define MAXVOLUME 100
#define MINVOLUME 0
#endif

#include <ArduinoOTA.h>
#ifndef USE_ETHERNET
#include <ESPAsyncWebServer.h>   // https://github.com/me-no-dev/ESPAsyncWebServer
#include <ESPAsyncWiFiManager.h> // https://github.com/tzapu/WiFiManager
#endif                           // USE_ETHERNET
#include <ESP32Encoder.h>        // https://github.com/madhephaestus/ESP32Encoder
#include <ElegantOTA.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <HTTPClient.h>
#include <SD.h>
#include <errno.h>
#include "ff.h"
#include <time.h>
// #include <SPIFFS.h>
#include "main.h"
#include "style.h"

#include <RCSwitch.h>
RCSwitch rcSwitchReveiver = RCSwitch();

// LAN8720A support?
#ifdef USE_ETHERNET
#ifndef ESP32
#ifdef defined(CONFIG_IDF_TARGET_ESP32S3)
// the ESP32-S3 is not detected by WebServer_WT32_ETH01.h
#define ESP32 1
#endif // CONFIG_IDF_TARGET_ESP32S3
#endif // ESP32
// #include <Ethernet.h>
#include <ETH.h>
#include <WebServer_WT32_ETH01.h>
#endif // USE_ETHERNET

#include <Wire.h>
TwoWire I2C_2 = TwoWire(1);
#define SSD1306_ADDRESS 0x3C

#include <Adafruit_SSD1306.h>
// #include <U8g2lib.h>

// #define USE_ARDUINO_AUDIO_TOOLS 1
#ifdef USE_ARDUINO_AUDIO_TOOLS
#include "AudioTools.h"
#include "AudioTools/AudioLibs/SPDIFOutput.h"
#include "AudioTools/AudioCodecs/CodecMP3Helix.h"
#else              // USE_ARDUINO_AUDIO_TOOLS
#include "Audio.h" //https://github.com/schreibfaul1/ESP32-audioI2S
#endif             // USE_ARDUINO_AUDIO_TOOLS

AsyncWebServer asyncWebServer(80);
AsyncWebSocket asyncWebSocket("/ws");
#ifndef USE_ETHERNET
DNSServer dnsServer;
#endif
char hostname[32 + 1];
const char compile_date[] = __DATE__ " " __TIME__;
esp_reset_reason_t reason;
char lastPlayedUrl[160];
char lastPlayedStreamTitle[128];
char lastPlayedStation[160];
char lastPlayedStationMetaDataUrl[160];
char currentSdFilePath[160];
volatile bool sdPlaybackFinished = false;
uint32_t playbackPositionSeconds = 0;
uint32_t playbackDurationSeconds = 0;
char id3Artist[128];
char id3Title[128];
unsigned long nextMetaDataRetrieve = 0;

JsonDocument configJSON;
// DynamicJsonDocument configJSON(4096);
bool configLoaded = false;
const char *CONFIGFILENAME = "/radioconf.json";
#define _MAX_JSONBUFFERSIZE 3072

static TaskHandle_t main_task_handle;

const char *ntpServer = "pool.ntp.org";
long gmtOffset_sec = 0;
int daylightOffset_sec = 60 * 60; // 1 hour
struct tm timeinfo;

RTC_NOINIT_ATTR int currentStationNum;

void resetId3Metadata()
{
  id3Artist[0] = '\0';
  id3Title[0] = '\0';
}

// #include <Button2.h>
// Button2 button3, button4;

// SPI GPIOs
#ifdef DAC2USE_TLV320
#define SD_CS SS
#define SPI_MOSI MOSI
#define SPI_MISO MISO
#define SPI_SCK SCK
#else
#ifdef DAC2USE_MAX98357A
#define SD_CS SS
#define SPI_MOSI MOSI
#define SPI_MISO MISO
#define SPI_SCK SCK
#else
#define SD_CS 13
#define SPI_MOSI 15
#define SPI_MISO 2
#define SPI_SCK 14
#endif
#endif

#ifdef DAC2USE_AC101
// I2S GPIOs, the names refer on AC101, AS1 Audio Kit V2.2 2379
#define I2S_DSIN 35 // pin not used
#define I2S_BCLK 27
#define I2S_LRC 26
#define I2S_MCLK 0
#define I2S_DOUT 25
#endif

#ifdef DAC2USE_ES8388
// I2S GPIOs, the names refer on ES8388, AS1 Audio Kit V2.2 3378
#define I2S_DSIN 35 // pin not used
#define I2S_BCLK 27
#define I2S_LRC 25
#define I2S_MCLK 0
#define I2S_DOUT 26
constexpr uint8_t ES8388_I2C_ADDRESS = 0x10;
constexpr uint8_t ES8388_DACCONTROL2_REGISTER = 0x18;
constexpr uint8_t ES8388_DAC_MCLK_RATIO_128 = 0x00;
#endif

#ifdef DAC2USE_MAX98357A
// https://github.com/yellobyte/ESP32-DevBoards-Getting-Started/tree/main/boards/YB-ESP32-S3-AMP
#define I2S_DSIN -1 // pin not used
#define I2S_BCLK 5
#define I2S_LRC 6
#define I2S_MCLK -1
#define I2S_DOUT 7
#endif

#ifdef DAC2USE_TLV320
// e.g. https://github.com/espressif/arduino-esp32/blob/master/variants/yb_esp32s3_dac/pins_arduino.h
#define I2S_DSIN -1 // pin not used
// #define I2S_BCLK I2S_BCLK // already defined
#define I2S_LRC I2S_LRCLK
#define I2S_MCLK -1 // pin not used
#define I2S_DOUT 7
#endif

#ifdef USE_ARDUINO_AUDIO_TOOLS
#define I2S_DSIN -1 // pin not used
#define I2S_BCLK 5
#define I2S_LRC 6
#define I2S_MCLK -1
#define I2S_DOUT 7
#endif

// I2C GPIOs
#define IIC_CLK 32
#define IIC_DATA 33

// buttons
// #define BUTTON_2_PIN 13             // shared with SPI_CS
#define BUTTON_3_PIN 19
// #define BUTTON_4_PIN 23
// #define BUTTON_5_PIN 18 // Stop
// #define BUTTON_6_PIN 5  // Play

int8_t IIC_EXTERNAL_CLK = 5;
int8_t IIC_EXTERNAL_DATA = 18;
int IIC_EXTERNAL_DATA_FREQ = 400000;

// amplifier enable
#ifndef DAC2USE_TLV320
#define GPIO_PA_EN 21
#else
// the yellobyte YB-ESP32-S3-DAC board has a TLV320 DAC with integrated amplifier and the 21 pin is used for TLV_RESET
#define GPIO_PA_EN GPIO_NUM_NC
#endif

int8_t ROTARY_ENCODER_A_CLK_PIN = 22;
int8_t ROTARY_ENCODER_B_DT_PIN = 19;
int8_t ROTARY_ENCODER_BUTTON_PIN = 23;
int8_t ROTARY_ENCODER_STEPS = 2;
ESP32Encoder rotaryEncoder;

// Switch S1: 1-OFF, 2-ON, 3-ON, 4-ON, 5-ON

#ifdef DAC2USE_AC101
static AC101 dac; // AC101
#endif

#ifdef DAC2USE_ES8388
static ES8388 dac; // ES8388 (new board)
#endif
RTC_NOINIT_ATTR int volume; // 0...100

int64_t RCSWITCH_VOLUP = 0;
int64_t RCSWITCH_VOLDOWN = 0;
int64_t RCSWITCH_NEXTSTATION = 0;
unsigned long long lastRcSwitchReceived = 0;

int8_t GPIO_SPDIFF_OUTPUT = GPIO_NUM_NC;
int8_t GPIO_RCSWITCH = GPIO_NUM_NC;
int8_t GPIO_PA_EN_EXTERNAL = GPIO_NUM_NC;
uint8_t GPIO_PA_EN_EXTERNAL_PIN_MODE = INPUT_PULLUP;
uint8_t GPIO_PA_EN_EXTERNAL_ACTIVE = HIGH;
uint8_t FORCE_MONO = false;
uint8_t ENABLE_SD_CARD = false;
bool foundSDCard = false;
String TIMEZONE_STRING = "Europe%2FBerlin";
#ifdef USE_ARDUINO_AUDIO_TOOLS

// const char *urls[] = {
//     "http://stream.srg-ssr.ch/m/rsj/mp3_128?12345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890"};

URLStream urlStream("ssid", "pass");
// URLStream urlStream(WiFi.cl);
// AudioSourceURL source(urlStream, urls, "audio/mp3");
// AudioSourceURL source(urlStream, "http://localhost/dummy.mp3", "audio/mp3");

MetaDataOutput outMetadata;
I2SStream i2s;
AudioInfo info(44100, 2, 16);
SPDIFOutput spdif;
// MP3DecoderHelix decoder;
// AudioPlayer player(source, i2s, decoder);
// AudioPlayer player(urlStream, i2s, decoder);
EncodedAudioStream outDeci2s(&i2s, new MP3DecoderHelix());      // Decoding stream
EncodedAudioStream out2decSpdif(&spdif, new MP3DecoderHelix()); // Decoding stream
MultiOutput multiOutput;
StreamCopy copier(multiOutput, urlStream); // copy url to decoders

// prototypes from old Audio.h
void audio_info(const char *info);
void audio_id3data(const char *info);
void audio_eof_mp3(const char *info);
void audio_showstation(const char *info);
void audio_showstreamtitle(const char *info);
void audio_bitrate(const char *info);
void audio_commercial(const char *info);
void audio_icyurl(const char *info);
void audio_lasthost(const char *info);
void audio_eof_speech(const char *info);
#else
Audio &getAudio()
{
  static Audio instance;
  return instance;
}
#endif

// #ifdef U8X8_HAVE_HW_SPI
// #include <SPI.h>
// #endif
// #ifdef U8X8_HAVE_HW_I2C
// #include <Wire.h>
// #endif/
// U8G2_SSD1306_128X32_UNIVISION_1_2ND_HW_I2C u8g2(U8G2_R0 /* rotation */, /* reset=*/U8X8_PIN_NONE, IIC_EXTERNAL_DATA, IIC_EXTERNAL_CLK);
// U8G2_SH1106_128X64_NONAME_F_2ND_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, 4, 5);

uint16_t _screen_width = 128;
uint16_t _screen_height = 32;

Adafruit_SSD1306 *display_ssd1306; // (_screen_width, _screen_height, &I2C_2, -1);
volatile boolean foundSSD1306Display = false;
// #####################################################################

time_t parseDateTime(const char *datetime)
{
  struct tm tm;
  memset(&tm, 0, sizeof(tm));

  // Parse "YYYY-MM-DD HH:MM:SS"
  sscanf(datetime, "%d-%d-%d %d:%d:%d",
         &tm.tm_year,
         &tm.tm_mon,
         &tm.tm_mday,
         &tm.tm_hour,
         &tm.tm_min,
         &tm.tm_sec);

  // Adjust values for struct tm
  tm.tm_year -= 1900; // Years since 1900
  tm.tm_mon -= 1;     // Months since January (0-11)
  tm.tm_isdst = -1;   // Let system determine DST

  return mktime(&tm);
}

boolean loadConfigFromFlash()
{
  static const char *TAG = "loadConfigFromFlash";
  File file;
  size_t len = 0;

  bool configFSWorking = false, configLoaded = false;
  if (!LittleFS.begin(true))
  {
    Serial.println("An Error has occurred while mounting SPIFFS - trying to format.");
    LittleFS.format();
    if (!LittleFS.begin(true))
    {
      Serial.println("..still failing to mount SPIFFS");
    }
    else
    {
      configFSWorking = true;
    }
  }
  else
  {
    configFSWorking = true;
  }
  Serial.printf("LittleFS: %d/%d\n", LittleFS.usedBytes(), LittleFS.totalBytes());
  DeserializationError derr;
  if (configFSWorking)
  {
    file = LittleFS.open(CONFIGFILENAME, FILE_READ);
    if (!file)
    {
      ESP_LOGI(TAG, "No saved config found.");
    }
    else
    {
      ESP_LOGI(TAG, "Found config (%d) in %s", file.size(), CONFIGFILENAME);

      unsigned char content[file.size()];
      len = file.readBytes((char *)content, file.size());
      file.close();
      ESP_LOGI(TAG, "Read %d bytes from file", len);
      ESP_LOG_BUFFER_HEXDUMP(TAG, content, len, ESP_LOG_DEBUG);
      if (len > 0)
      {
        derr = deserializeJson(configJSON, content);
        if (derr == DeserializationError::Ok)
        {
          configLoaded = true;
        }
      }
    }
    LittleFS.end();
  }
  if (!configLoaded)
  {
    derr = deserializeJson(configJSON, _DEFAULT_CONFIG);
    if (derr == DeserializationError::Ok)
    {
      // configLoaded = true;
    }
  }
  Serial.printf("configLoaded: %d size: %d stations: %d\r\n", configLoaded, configJSON.size(), configJSON["stations"].size());
  return configLoaded;
}

void collectSdContent(File &directory, JsonArray &directories, JsonArray &files)
{
  File entry = directory.openNextFile();
  while (entry)
  {
    FILINFO info;
    String path = entry.path();
    FRESULT result = f_stat(entry.path(), &info);
    String filename = path.substring(path.lastIndexOf('/') + 1);
    filename.toLowerCase();

    bool hiddenEntry = filename.startsWith(".") ||
                       (result == FR_OK && ((info.fattrib & AM_HID) || (info.fattrib & AM_SYS))); // hidden or system file
                                                                                                  //  filename == "wpsettings.dat" ||
                                                                                                  //  filename == "system volume information" ||
                                                                                                  //  filename == "indexervolumeguid" ||
                                                                                                  //  filename == "$recycle.bin" ||
                                                                                                  //  filename == "desktop.ini" ||
                                                                                                  //  filename == "thumbs.db"

    if (!hiddenEntry && entry.isDirectory())
    {
      directories.add(path);
      collectSdContent(entry, directories, files);
    }
    else if (!hiddenEntry)
    {
      files.add(path);
    }
    entry.close();
    entry = directory.openNextFile();
  }
}

bool isValidSdPath(const String &path)
{
  if (!path.startsWith("/") || path.indexOf('\\') >= 0)
  {
    return false;
  }
  if (path == "/")
  {
    return true;
  }
  if (path.endsWith("/"))
  {
    return false;
  }

  int componentStart = 1;
  while (componentStart < path.length())
  {
    int componentEnd = path.indexOf('/', componentStart);
    if (componentEnd < 0)
    {
      componentEnd = path.length();
    }
    String component = path.substring(componentStart, componentEnd);
    if (component.isEmpty() || component == "." || component == "..")
    {
      return false;
    }
    componentStart = componentEnd + 1;
  }
  return true;
}

bool isValidSdMp3Path(const String &path)
{
  String lowercasePath = path;
  lowercasePath.toLowerCase();
  return isValidSdPath(path) && path != "/" && lowercasePath.endsWith(".mp3");
}

bool findFirstSdMp3(File &directory, String &path)
{
  File entry = directory.openNextFile();
  while (entry)
  {
    String entryPath = entry.path();
    String filename = entryPath.substring(entryPath.lastIndexOf('/') + 1);
    filename.toLowerCase();
    bool found = false;
    if (!filename.startsWith("."))
    {
      if (entry.isDirectory())
      {
        found = findFirstSdMp3(entry, path);
      }
      else if (isValidSdMp3Path(entryPath))
      {
        path = entryPath;
        found = true;
      }
    }
    entry.close();
    if (found)
    {
      return true;
    }
    entry = directory.openNextFile();
  }
  return false;
}

bool startSdPlayback(const String &path);

bool findAdjacentSdMp3(File &directory, const String &currentPath, int direction,
                       bool &currentFound, bool &searchComplete, String &previousPath, String &adjacentPath)
{
  File entry = directory.openNextFile();
  while (entry)
  {
    String entryPath = entry.path();
    String filename = entryPath.substring(entryPath.lastIndexOf('/') + 1);
    filename.toLowerCase();
    bool foundNext = false;
    if (!filename.startsWith("."))
    {
      if (entry.isDirectory())
      {
        foundNext = findAdjacentSdMp3(entry, currentPath, direction, currentFound,
                                      searchComplete, previousPath, adjacentPath);
      }
      else if (isValidSdMp3Path(entryPath))
      {
        if (direction < 0)
        {
          if (entryPath == currentPath)
          {
            searchComplete = true;
            if (!previousPath.isEmpty())
            {
              adjacentPath = previousPath;
              foundNext = true;
            }
          }
          else if (!searchComplete)
          {
            previousPath = entryPath;
          }
        }
        else if (currentFound)
        {
          adjacentPath = entryPath;
          foundNext = true;
        }
        else if (entryPath == currentPath)
        {
          currentFound = true;
        }
      }
    }
    entry.close();
    if (foundNext || searchComplete)
    {
      return foundNext;
    }
    entry = directory.openNextFile();
  }
  return false;
}

bool findAdjacentSdMp3Path(const String &currentPath, int direction, String &adjacentPath)
{
  File root = SD.open("/");
  if (!root || !root.isDirectory())
  {
    if (root)
    {
      root.close();
    }
    Serial.println("Cannot change SD track: unable to open SD card root");
    return false;
  }

  bool currentFound = false;
  bool searchComplete = false;
  String previousPath;
  bool foundAdjacent = findAdjacentSdMp3(root, currentPath, direction, currentFound,
                                         searchComplete, previousPath, adjacentPath);
  root.close();
  if (!currentFound)
  {
    Serial.printf("Current SD track was not found: %s\r\n", currentPath.c_str());
  }
  return foundAdjacent;
}

void changeSdTrackBy(int64_t direction)
{
  if (currentSdFilePath[0] == '\0' || direction == 0)
  {
    return;
  }

  String currentPath = currentSdFilePath;
  String targetPath = currentPath;
  while (direction != 0)
  {
    String adjacentPath;
    int step = direction > 0 ? 1 : -1;
    if (!findAdjacentSdMp3Path(targetPath, step, adjacentPath))
    {
      Serial.printf("No %s SD MP3 file\r\n", step > 0 ? "next" : "previous");
      break;
    }
    targetPath = adjacentPath;
    direction -= step;
  }

  if (targetPath != currentPath && !startSdPlayback(targetPath))
  {
    Serial.printf("Failed to start SD playback: %s\r\n", targetPath.c_str());
  }
}

void playNextSdMp3()
{
  String nextPath;
  if (!findAdjacentSdMp3Path(currentSdFilePath, 1, nextPath))
  {
    currentSdFilePath[0] = '\0';
    Serial.println("No next MP3 file on the SD card");
    return;
  }
  if (!startSdPlayback(nextPath))
  {
    currentSdFilePath[0] = '\0';
    Serial.printf("Failed to continue SD playback: %s\r\n", nextPath.c_str());
  }
}

bool startSdPlayback(const String &path)
{
#ifdef USE_ARDUINO_AUDIO_TOOLS
  return false;
#else
  String playbackPath = path;
  int extensionStart = playbackPath.length() - 4;
  playbackPath[extensionStart + 1] = 'm';
  playbackPath[extensionStart + 2] = 'p';
  playbackPath[extensionStart + 3] = '3';
  resetId3Metadata();
  if (!getAudio().connecttoFS(SD, playbackPath.c_str()))
  {
    return false;
  }
  snprintf(currentSdFilePath, sizeof(currentSdFilePath), "%s", path.c_str());
  sdPlaybackFinished = false;
  playbackPositionSeconds = 0;
  playbackDurationSeconds = 0;
  lastPlayedStationMetaDataUrl[0] = 0;
  nextMetaDataRetrieve = 0;
  currentStationNum = -1;
  String filename = path.substring(path.lastIndexOf('/') + 1);
  String currentPlaying = "SD: " + path;
  snprintf(lastPlayedUrl, sizeof(lastPlayedUrl), "%s", currentPlaying.c_str());
  asyncWebSocket.textAll("C\t" + currentPlaying);
  audio_showstation("SD card");
  audio_showstreamtitle(filename.c_str());
  return true;
#endif
}

bool playFirstSdMp3()
{
  if (!foundSDCard)
  {
    Serial.println("Cannot play first SD MP3: SD card is unavailable");
    return false;
  }

  File root = SD.open("/");
  if (!root || !root.isDirectory())
  {
    if (root)
    {
      root.close();
    }
    Serial.println("Cannot play first SD MP3: unable to open SD card root");
    return false;
  }
  String path;
  bool found = findFirstSdMp3(root, path);
  root.close();
  if (!found)
  {
    Serial.println("No MP3 files found on the SD card");
    return false;
  }

#ifdef USE_ARDUINO_AUDIO_TOOLS
  Serial.println("SD playback is not supported by the AudioTools backend");
  return false;
#else
  if (!startSdPlayback(path))
  {
    Serial.printf("Failed to start SD playback: %s\r\n", path.c_str());
    return false;
  }
  return true;
#endif
}

struct SdUploadState
{
  File file;
  String path;
  char resumeUrl[sizeof(lastPlayedUrl)];
  const char *errorMessage;
  int status;
  bool created;

  SdUploadState() : errorMessage(nullptr), status(200), created(false)
  {
    resumeUrl[0] = '\0';
  }
};

void playUrl(const char *url);

void stopWebStreamForSdUpload(SdUploadState &upload)
{
  if (currentSdFilePath[0] != '\0' || lastPlayedUrl[0] == '\0')
  {
    return;
  }

#ifdef USE_ARDUINO_AUDIO_TOOLS
  memcpy(upload.resumeUrl, lastPlayedUrl, sizeof(upload.resumeUrl));
  copier.setActive(false);
  urlStream.end();
#else
  if (getAudio().isRunning())
  {
    memcpy(upload.resumeUrl, lastPlayedUrl, sizeof(upload.resumeUrl));
    getAudio().stopSong();
  }
#endif
}

void resumeWebStreamAfterSdUpload(const char *url)
{
  if (url[0] != '\0' && currentSdFilePath[0] == '\0' && strcmp(url, lastPlayedUrl) == 0)
  {
    playUrl(url);
  }
}

void setAmpEnabled(boolean enable)
{
  // Enable amplifier
  if (GPIO_PA_EN != GPIO_NUM_NC)
  {
    pinMode(GPIO_PA_EN, OUTPUT);
    digitalWrite(GPIO_PA_EN, enable ? HIGH : LOW);
  }
}

int getUTCOffsetMinutes()
{
  HTTPClient http;
  http.setTimeout(2000);
  int utcoffsetminutes = 0;
  // this includes DST!
  if (http.begin("http://iot.thje.net/time.php?utcoffset&tz=" + TIMEZONE_STRING))
  {
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK)
    {
      String payload = http.getString();
      utcoffsetminutes = payload.toInt();
      // timeClient.setTimeOffset(utcoffsetminutes);
      ESP_LOGI("getUTCOffsetMinutes()", "UTC OFFSET: %dmin", utcoffsetminutes);
      http.end();
    }
    else
    {
      ESP_LOGE("getUTCOffsetMinutes()", "HTTP CODE: %d", httpCode);
      return utcoffsetminutes;
    }
  }
  else
  {
    ESP_LOGE("getUTCOffsetMinutes()", "Failed to get UTC Offset");
  }
  return utcoffsetminutes;
}

void drawDisplay()
{
  if (foundSSD1306Display)
  {
    display_ssd1306->clearDisplay();
    display_ssd1306->setTextColor(WHITE);
    display_ssd1306->setTextSize(1);
    display_ssd1306->setCursor(0, 0);
    String lastPlayedStationS = String(lastPlayedStation);
    char buff[100];
    int16_t x1, y1;
    uint16_t w = _screen_width + 1, h;
    display_ssd1306->setTextWrap(false);
    sprintf(buff, "%s%s", currentStationNum < 0 ? "" : "" + String(currentStationNum) + ": ", //
            lastPlayedStation);
    display_ssd1306->println(buff);
    display_ssd1306->setTextWrap(true);
    display_ssd1306->println(lastPlayedStreamTitle);

    display_ssd1306->setCursor(0, _screen_height - 7);
    getLocalTime(&timeinfo);
    strftime(buff, sizeof(buff), timeinfo.tm_sec % 2 == 0 ? "%H:%M" : "%H %M", &timeinfo);
    display_ssd1306->println(buff);

    display_ssd1306->getTextBounds(buff, 0, 0, &x1, &y1, &w, &h);

    int volBarX = w - x1 + 3;
    int mapped = map(volume, 0, MAXVOLUME, 0, _screen_width - volBarX);
    for (int y = _screen_height - 4; y < _screen_height - 1; y++)
    {
      display_ssd1306->drawLine(volBarX, y, volBarX + mapped, y, WHITE);
      display_ssd1306->drawLine(volBarX + mapped + 1, y, _screen_width - 1, y, BLACK);
    }
    display_ssd1306->drawLine(volBarX, _screen_height - 1, _screen_width, _screen_height - 1, WHITE);

    display_ssd1306->display();
  }
}

void setVolume(int value, boolean justTemporary = false)
{
  // Serial.printf("Volume set to: %d\r\n", value);
  if (value > MAXVOLUME)
  {
    value = MAXVOLUME;
  }
  if (value < MINVOLUME)
  {
    value = MINVOLUME;
  }

  if (!justTemporary)
  {
    volume = value;
  }
#ifdef DAC2USE_ES8388
  dac.volume(ES8388::ES_MAIN, value);
  dac.volume(ES8388::ES_OUT1, value);
  dac.volume(ES8388::ES_OUT2, value);
  dac.mute(ES8388::ES_OUT1, false);
  dac.mute(ES8388::ES_OUT2, false);
  dac.mute(ES8388::ES_MAIN, false);
#endif

#ifdef DAC2USE_AC101
  dac.SetVolumeSpeaker(value);
  dac.SetVolumeHeadphone(value);
#endif

#ifdef DAC2USE_MAX98357A
  // not special DAC commands available, set it via the library
  // audio.setVolume(map(volume, 0, 100, 0, 21));
  getAudio().setVolume(volume);
#endif

#ifdef DAC2USE_TLV320
  // activate headphone output and set headphone volume
  if (!dac.configHeadphoneOutput(true,  // enable headphone output
                                 false, // HP(L/R) output driver acts as headphone driver
                                 map(volume, 0, MAXVOLUME, 0, 127)))
  { // set volume (allowed range: 0(quiet)...127(loud))
    Serial.println("Failed to configure headphone output!");
  }

  // activate speaker output and set speaker volume
  if (!dac.configSpeakerOutput(true, // enable speaker output
                               map(volume, 0, MAXVOLUME, 0, 127)))
  { // set volume (allowed range: 0(quiet)...127(loud))
    Serial.println("Failed to configure speaker output!");
  }
#endif
  if (!justTemporary)
  {
    asyncWebSocket.textAll("V\t" + String(volume) + "\t" + String(MAXVOLUME));
    drawDisplay();
  }
}

void actionPlayPause()
{
#ifdef USE_ARDUINO_AUDIO_TOOLS
  // TODO: implement
#else
  getAudio().pauseResume();
#endif
}
void actionVolumeUp() { setVolume(volume + 1); }
void actionVolumeDown() { setVolume(volume - 1); }

void actionUpdateStarting()
{
  setAmpEnabled(false);

// mute!
#ifdef DAC2USE_ES8388
  dac.mute(ES8388::ES_OUT1, true);
  dac.mute(ES8388::ES_OUT2, true);
  dac.mute(ES8388::ES_MAIN, true);
#endif

#ifdef USE_ARDUINO_AUDIO_TOOLS
  // TODO: implement
  // player.stop();
  copier.setActive(false);
#else
  getAudio().stopSong();
#endif

  if (foundSSD1306Display)
  {
    display_ssd1306->clearDisplay();
    display_ssd1306->setTextColor(WHITE);
    display_ssd1306->setTextSize(2);
    display_ssd1306->setCursor(0, 0);
    display_ssd1306->println("Updating");
    display_ssd1306->display();
  }
  asyncWebSocket.textAll("C\tOTA Updating...");
  asyncWebSocket.textAll("AINF\tOTA Updating...");
  asyncWebSocket.textAll("ASTT\tOTA Updating...");
}

// void buttonClick(Button2 &btn)
// {
//   if (btn == button4)
//   {
//   }
//   // else if (btn == button5)
//   // {
//   //   actionPlayPause();
//   // }
//   // else if (btn == button6)
//   // {
//   //   actionVolumeUp();
//   // }
// }

#ifdef USE_ARDUINO_AUDIO_TOOLS

// callback for meta data
void printMetaData(MetaDataType type, const char *str, int len)
{
  Serial.print("==> ");
  Serial.print(toStr(type));
  Serial.print(": ");
  Serial.println(str);

  // if (foundSSD1306Display)
  // {
  //   if (type == MetaDataType::StreamTitle)
  //   {
  //     display_ssd1306->clearDisplay();
  //     display_ssd1306->setTextColor(WHITE);
  //     display_ssd1306->setTextSize(1);
  //     display_ssd1306->setCursor(0, 0);
  //     display_ssd1306->println(toStr(type));
  //     display_ssd1306->println(str);
  //     drawDisplay();
  //   }
  // }
}
#endif

void getStationMetaDataInfo()
{
  // Serial.printf("getStationMetaDataInfo():: lastPlayedStationMetaDataUrl(%d): %s\r\n", strlen(lastPlayedStationMetaDataUrl), lastPlayedStationMetaDataUrl);
  if (lastPlayedStationMetaDataUrl == NULL || strlen(lastPlayedStationMetaDataUrl) == 0)
  {
    // nextMetaDataRetrieve = 0;
    return;
  }
  // Serial.printf("lastPlayedStationMetaDataUrl: %s\r\n", lastPlayedStationMetaDataUrl);
  if (1 == 1)
  {

    char buff[128];
    HTTPClient http;
    // WiFiClient newClient;
    if (http.begin(lastPlayedStationMetaDataUrl))
    {
      int httpCode = http.GET();
      if (httpCode > 0)
      {
        // HTTP header has been send and Server response header has been handled
        // Serial.printf("[HTTP] GET... code: %d\n", httpCode);

        // file found at server
        if (httpCode == HTTP_CODE_OK)
        {
          String payload = http.getString();
          // Serial.println(payload);
          JsonDocument doc;
          DeserializationError derr = deserializeJson(doc, payload);
          if (derr == DeserializationError::Ok)
          {
            if (doc["EventType"].is<String>() && doc["ArtistName"].is<String>() && doc["TrackTitle"].is<String>())
            {
              if (doc["EventType"].as<String>() == "S")
              {
                if (doc["EventFinish"].is<String>())
                {
                  // Parse the JSON and check the event Date /End to be within time
                  getLocalTime(&timeinfo);
                  sprintf(buff, "%s", doc["EventFinish"].as<String>().c_str());
                  time_t eventFinish = parseDateTime(buff);
                  time_t currentTime = mktime(&timeinfo);
                  double diffTime = difftime(eventFinish, currentTime);
                  // wintertime matches with   "gmtOffset_sec": 3600,
                  if (diffTime > 0.0 && diffTime < 10 * 60)
                  {
                    double secondsUntilNextCheck = diffTime > 2.0 ? diffTime - 2.0 : 1.0;
                    nextMetaDataRetrieve = millis() + static_cast<unsigned long>(secondsUntilNextCheck * 1000.0);
                    Serial.print("ef: ");
                    Serial.print(doc["EventFinish"].as<String>());
                    Serial.print("\tcurr: ");
                    Serial.print(currentTime);
                    Serial.print("\tfin: ");
                    Serial.print(eventFinish);
                    Serial.print("\t");
                    Serial.printf("adjusted nextMetaDataRetrieve: %f to %lu\r\n", diffTime, nextMetaDataRetrieve);
                  }
                  // Serial.println(doc["EventFinish"].as<String>());
                  // Serial.println(diffTime);
                }
                // Serial.println(doc["eventType"].as<String>());
                // Serial.println(doc["eventSongArtist"].as<String>());
                // Serial.println(doc["eventSongTitle"].as<String>());
                // snprintf(buff, sizeof(buff), "%s - %s", doc["ArtistName"].as<String>().c_str(), doc["TrackTitle"].as<String>().c_str());
                // if (!strcmp(buff, lastPlayedStreamTitle))
                // {
                //   strcpy(lastPlayedStreamTitle, buff);
                //   audio_showstreamtitle(lastPlayedStreamTitle);
                // }
                snprintf(lastPlayedStreamTitle, sizeof(buff), "%s - %s", doc["ArtistName"].as<String>().c_str(), doc["TrackTitle"].as<String>().c_str());
                audio_showstreamtitle(lastPlayedStreamTitle);
              }
              else
              {
                Serial.printf("EventType is not S...\r\n");
              }
            }
            else
            {
              Serial.printf("EventType || ArtistName || TrackTitle not set\r\n");
            }
          }
          else
          {
            Serial.printf("DeserializationError: %d\r\n", derr);
          }
        }
      }
      else
      {
        Serial.printf("[HTTP]getStationMetaDataInfo GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
      }
    }
    else
    {
      Serial.printf("[HTTP]getStationMetaDataInfo begin... failed\r\n");
    }
  }
}

void playUrl(const char *url)
{
  currentSdFilePath[0] = '\0';
  sdPlaybackFinished = false;
  playbackPositionSeconds = 0;
  playbackDurationSeconds = 0;
  int oldVol = volume;
  setVolume(0, true);
  // setAmpEnabled(false);
  resetId3Metadata();
  audio_showstreamtitle("");
  lastPlayedStation[0] = 0;

  JsonArray array = configJSON["stations"].as<JsonArray>();
  int i = 0;
  currentStationNum = -1;
  for (JsonVariant v : array)
  {
    if (!strncmp(url, v["url"].as<String>().c_str(), strlen(url)))
    {
      // Serial.print("FOUND::: ");
      currentStationNum = i;
      sprintf(lastPlayedStation, "%s", v["name"].as<String>().c_str());
      if (v["name"].is<String>())
      {
        sprintf(lastPlayedStationMetaDataUrl, "%s", v["metadata"].as<String>().c_str());
        if (strncmp(lastPlayedStationMetaDataUrl, "http", 4) != 0)
        {
          lastPlayedStationMetaDataUrl[0] = 0;
        }
      }
      else
      {
        lastPlayedStationMetaDataUrl[0] = 0;
      }
    }
    // Serial.println(v.as<string>().c_str());
    i++;
  }

  String surl = String(url);
  if (strlen(lastPlayedStation) == 0)
  {
    sprintf(lastPlayedStation, "%s", surl.substring(surl.lastIndexOf("/") + 1).c_str());
  }
  audio_showstation(lastPlayedStation);
  strcpy(lastPlayedUrl, url);
  asyncWebSocket.textAll("C\t" + String(url));

#ifdef USE_ARDUINO_AUDIO_TOOLS
  // urls[0] = url;
  // source = AudioSourceURL(urlStream, urls, "audio/mp3");
  // source.selectStream(0);
  // player.stop();
  // source.urlArray[0] = url;
  // urlStream.urlArray
  // source.selectStream(url);
  // player.play();
  // urlStream.begin(url,"audio/mp3");
  copier.setActive(false);

  if (surl.lastIndexOf(".m3u") == surl.length() - 4)
  {
    Serial.printf("playUrl:: playlist detected\r\n");

    HTTPClient http;
    if (http.begin(url))
    {
      int httpCode = http.GET();
      // Serial.printf("playUrl:: httpCode %d\r\n", httpCode);
      if (httpCode > 0)
      {
        // file found at server
        if (httpCode == HTTP_CODE_OK)
        {
          String payload = http.getString();
          // Serial.printf("playUrl:: payload %s\r\n", payload.c_str());

          // assume easiest format
          payload.trim();
          surl = payload;
        }
        http.end();
      }
    }
  }

  urlStream.begin(surl.c_str());
  copier.setActive(true);
#else
  getAudio().connecttohost(url);

  nextMetaDataRetrieve = millis() + 5000;
#endif

  // setAmpEnabled(true);
  setVolume(oldVol, true);
}

void changeStationIndex(int newIndex, boolean wraparound = false)
{
  if (currentStationNum == newIndex)
  {
    return;
  }
  JsonArray array = configJSON["stations"].as<JsonArray>();
  int i = 0;
  if (wraparound)
  {
    newIndex = newIndex % array.size();
  }
  for (JsonVariant v : array)
  {
    if (i == newIndex)
    {
      currentStationNum = newIndex;
      playUrl(v["url"].as<String>().c_str());
      return;
    }
    i++;
  }
  // not found, not changing anything
}

void onWebSocketEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
                      void *arg, uint8_t *data, size_t len)
{
  AwsFrameInfo *info = (AwsFrameInfo *)arg;
  switch (type)
  {
  case WS_EVT_CONNECT:
    // Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
    client->text("C\t" + String(lastPlayedUrl));
    client->text("ASTT\t" + String(lastPlayedStreamTitle));
    client->text("ASTA\t" + String(lastPlayedStation));
    client->text("V\t" + String(volume) + "\t" + String(MAXVOLUME));
    client->text("TIME\t" + String(playbackPositionSeconds) + "\t" + String(playbackDurationSeconds));
    break;
  case WS_EVT_DISCONNECT:
    // Serial.printf("WebSocket client #%u disconnected\n", client->id());
    break;
  case WS_EVT_DATA:
    // handleWebSocketMessage(arg, data, len);
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)
    {
      data[len] = 0;
      if (strcmp((char *)data, "stationdown") == 0)
      {
        if (currentSdFilePath[0] != '\0')
        {
          changeSdTrackBy(-1);
        }
        else
        {
          changeStationIndex(currentStationNum - 1);
        }
      }
      else if (strcmp((char *)data, "stationup") == 0)
      {
        if (currentSdFilePath[0] != '\0')
        {
          changeSdTrackBy(1);
        }
        else
        {
          changeStationIndex(currentStationNum + 1);
        }
      }
      else if (strcmp((char *)data, "playpause") == 0)
      {
        actionPlayPause();
      }
      else if (strcmp((char *)data, "voldown") == 0)
      {
        setVolume(volume - 1);
      }
      else if (strcmp((char *)data, "volup") == 0)
      {
        setVolume(volume + 1);
      }
    }
    break;
  case WS_EVT_PONG:
    break;
  case WS_EVT_ERROR:
    break;
  }
}

String loadStringFromConfig(const char *key, String defaultValue)
{
  if (configJSON[key].is<String>())
  {
    return configJSON[key].as<String>();
  }
  else
  {
    configJSON[key] = defaultValue;
  }
  return defaultValue;
}

int loadIntFromConfig(const char *key, int defaultValue)
{
  if (configJSON[key].is<int>())
  {
    return configJSON[key].as<int>();
  }
  else
  {
    configJSON[key] = defaultValue;
  }
  return defaultValue;
}

#ifdef USE_ETHERNET

void SA2_ETH01_event(WiFiEvent_t event)
{
  WT32_ETH01_event(event);
  switch (event)
  {
// #if USING_CORE_ESP32_CORE_V200_PLUS
#if ((defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 2)) && (ARDUINO_ESP32_GIT_VER != 0x46d5afb1))

  case ARDUINO_EVENT_ETH_START:
    // set eth hostname here
    ETH.setHostname(hostname);
    break;

#else
  case SYSTEM_EVENT_ETH_START:
    // set eth hostname here
    ETH.setHostname(hostname);
    break;

#endif

  default:
    break;
  }
}
#endif // USE_ETHERNET

void setup()
{
  Serial.println("\r\nsetup");
  reason = esp_reset_reason();
  main_task_handle = xTaskGetCurrentTaskHandle();

  if ((reason == ESP_RST_POWERON) || (reason == ESP_RST_UNKNOWN))
  {
    currentStationNum = -1;
    volume = ((MAXVOLUME - MINVOLUME) / 3) * 2;
  }

  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT == 1
  // we continue only when serial port becomes available: only needed for board revision 3.x
  // disable when not connected to USB
  // while (!Serial)
  //   ;
#endif

  uint64_t chipid = ESP.getEfuseMac(); // The chip ID is essentially its MAC
                                       // address(length: 6 bytes).
  Serial.println(F("===== CHIP INFO ====="));
  Serial.printf_P(PSTR("ChipID:            %04X%08X\r\n"),
                  (uint16_t)(chipid >> 32), (uint32_t)chipid);
  Serial.printf_P(PSTR("ChipCores:         %d\r\n"), ESP.getChipCores());
  Serial.printf_P(PSTR("CpuFreqMHz:        %3d\r\n"), ESP.getCpuFreqMHz());
  Serial.printf_P(PSTR("ChipRevision:      %d\r\n"), ESP.getChipRevision());
  Serial.printf_P(PSTR("FreeHeap:          %3d\r\n"), ESP.getFreeHeap());
  Serial.printf_P(PSTR("CycleCount:        %3d\r\n"), ESP.getCycleCount());
  Serial.printf_P(PSTR("SdkVersion:        %s\r\n"), ESP.getSdkVersion());
  Serial.printf_P(PSTR("FlashChipSize:     %3d\r\n"), ESP.getFlashChipSize());
  // DebugHWSerial.printf("FlashChipRealSize: %3d\n"),
  // ESP.getFlashChipRealSize());
  Serial.printf_P(PSTR("FlashChipSpeed:    %3d\r\n"), ESP.getFlashChipSpeed());
  Serial.printf_P(PSTR("FlashChipMode:     %d\r\n"), ESP.getFlashChipMode());
  Serial.printf_P(PSTR("SketchSize:        %d\r\n"), ESP.getSketchSize());
  Serial.printf_P(PSTR("FreeSketchSpace:   %d\r\n"), ESP.getFreeSketchSpace());
  Serial.printf_P(PSTR("ArduinoStack:      %d\r\n"), getArduinoLoopTaskStackSize());
  Serial.printf_P(PSTR("ArduinoVersion:    %d.%d.%d\r\n"),
                  ESP_ARDUINO_VERSION_MAJOR,
                  ESP_ARDUINO_VERSION_MINOR,
                  ESP_ARDUINO_VERSION_PATCH);

  // pinMode(BUTTON_3_PIN, INPUT_PULLUP);
  // pinMode(BUTTON_4_PIN, INPUT_PULLUP);
  // pinMode(BUTTON_5_PIN, INPUT_PULLUP);
  // pinMode(BUTTON_6_PIN, INPUT_PULLUP);

  // button3.begin(BUTTON_3_PIN);
  // button3.setClickHandler(buttonClick);
  // button4.begin(BUTTON_4_PIN);
  // button4.setClickHandler(buttonClick);
  // button5.begin(BUTTON_5_PIN);
  // button5.setClickHandler(buttonClick);
  // button6.begin(BUTTON_6_PIN);
  // button6.setClickHandler(buttonClick);

  configLoaded = loadConfigFromFlash();

  sprintf(hostname, "A1S-Radio-%04X%08X", (uint16_t)(chipid >> 32),
          (uint32_t)chipid);

#ifdef USE_ETHERNET
  Serial.printf("Starting ETH01...");
  // To be called before ETH.begin()
  // WT32_ETH01_onEvent();
  // replace by custom handler to set hostname
  WiFi.onEvent(SA2_ETH01_event);

  // bool begin(uint8_t phy_addr=ETH_PHY_ADDR, int power=ETH_PHY_POWER, int mdc=ETH_PHY_MDC, int mdio=ETH_PHY_MDIO,
  //            eth_phy_type_t type=ETH_PHY_TYPE, eth_clock_mode_t clk_mode=ETH_CLK_MODE);
  // ETH.begin(ETH_PHY_ADDR, ETH_PHY_POWER, ETH_PHY_MDC, ETH_PHY_MDIO, ETH_PHY_TYPE, ETH_CLK_MODE);
  ETH.begin(ETH_PHY_ADDR, ETH_PHY_POWER);

  // Static IP, leave without this line to get IP via DHCP
  // bool config(IPAddress local_ip, IPAddress gateway, IPAddress subnet, IPAddress dns1 = 0, IPAddress dns2 = 0);
  // ETH.config(myIP, myGW, mySN, myDNS);

  Serial.printf("ETH01 connecting");
  while (!WT32_ETH01_isConnected())
  {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("ETH01 connected!\n");

  if (WT32_ETH01_isConnected())
  {
    Serial.printf("ETH.linkSpeed(): %d\r\n", ETH.linkSpeed());
    Serial.print("IP: ");
    Serial.println(ETH.localIP());
  }

#endif // USE_ETHERNET

#ifndef USE_ETHERNET
  WiFi.setHostname(hostname);
  AsyncWiFiManager wifiManager(&asyncWebServer, &dnsServer);
  wifiManager.setConnectTimeout(30);
  // // wifiManager.resetSettings();
  wifiManager.autoConnect(hostname, NULL);

  // //  WiFi.begin("Galaxy A55 5G FF2A", "12345678");
  // while (WiFi.status() != WL_CONNECTED)
  // {
  //   delay(500);
  //   Serial.print(".");
  // }

  // WiFi.setDNS(IPAddress(8, 8, 8, 8), IPAddress(8, 8, 4, 4));
  // IPAddress dnsAddress = WiFi.dnsIP(0);
  // Serial.printf("DNS: %s\n", dnsAddress.toString().c_str());
  // dnsAddress = WiFi.dnsIP(1);
  // Serial.printf("DNS: %s\n", dnsAddress.toString().c_str());

#endif // USE_ETHERNET
  if (configLoaded)
  {
    // only load volume from config if not reset
    if ((reason == ESP_RST_POWERON) || (reason == ESP_RST_UNKNOWN))
    {
      volume = loadIntFromConfig("volume", volume);
      if (volume > MAXVOLUME)
      {
        volume = (((MAXVOLUME - MINVOLUME) / 3) * 2);
      }
    }
    _screen_width = loadIntFromConfig("SCREEN_WIDTH", _screen_width);
    _screen_height = loadIntFromConfig("SCREEN_HEIGHT", _screen_height);
    IIC_EXTERNAL_CLK = loadIntFromConfig("IIC_EXTERNAL_CLK", IIC_EXTERNAL_CLK);
    IIC_EXTERNAL_DATA = loadIntFromConfig("IIC_EXTERNAL_DATA", IIC_EXTERNAL_DATA);
    ROTARY_ENCODER_A_CLK_PIN = loadIntFromConfig("ROTARY_ENCODER_A_CLK_PIN", ROTARY_ENCODER_A_CLK_PIN);
    ROTARY_ENCODER_B_DT_PIN = loadIntFromConfig("ROTARY_ENCODER_B_DT_PIN", ROTARY_ENCODER_B_DT_PIN);
    ROTARY_ENCODER_BUTTON_PIN = loadIntFromConfig("ROTARY_ENCODER_BUTTON_PIN", ROTARY_ENCODER_BUTTON_PIN);
    ROTARY_ENCODER_STEPS = loadIntFromConfig("ROTARY_ENCODER_STEPS", ROTARY_ENCODER_STEPS);
    GPIO_RCSWITCH = loadIntFromConfig("GPIO_RCSWITCH", GPIO_RCSWITCH);
    RCSWITCH_VOLUP = loadIntFromConfig("RCSWITCH_VOLUP", RCSWITCH_VOLUP);
    RCSWITCH_VOLDOWN = loadIntFromConfig("RCSWITCH_VOLDOWN", RCSWITCH_VOLDOWN);
    RCSWITCH_NEXTSTATION = loadIntFromConfig("RCSWITCH_NEXTSTATION", RCSWITCH_NEXTSTATION);
    GPIO_SPDIFF_OUTPUT = loadIntFromConfig("GPIO_SPDIFF_OUTPUT", GPIO_SPDIFF_OUTPUT);
    GPIO_PA_EN_EXTERNAL = loadIntFromConfig("GPIO_PA_EN_EXTERNAL", GPIO_PA_EN_EXTERNAL);
    GPIO_PA_EN_EXTERNAL_PIN_MODE = loadIntFromConfig("GPIO_PA_EN_EXTERNAL_PIN_MODE", GPIO_PA_EN_EXTERNAL_PIN_MODE);
    GPIO_PA_EN_EXTERNAL_ACTIVE = loadIntFromConfig("GPIO_PA_EN_EXTERNAL_ACTIVE", GPIO_PA_EN_EXTERNAL_ACTIVE);
    FORCE_MONO = loadIntFromConfig("FORCE_MONO", FORCE_MONO);
    ENABLE_SD_CARD = loadIntFromConfig("ENABLE_SD_CARD", ENABLE_SD_CARD);
    TIMEZONE_STRING = loadStringFromConfig("TIMEZONE_STRING", TIMEZONE_STRING);

    if (IIC_EXTERNAL_DATA != GPIO_NUM_NC && IIC_EXTERNAL_CLK != GPIO_NUM_NC)
    {
      Serial.printf("Starting 2nd I2C on data: %d clk: %d...", IIC_EXTERNAL_DATA, IIC_EXTERNAL_CLK);

      // if (!getAudio().setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT, I2S_MCLK))
      if (IIC_EXTERNAL_DATA == I2S_BCLK || IIC_EXTERNAL_DATA == I2S_LRC || IIC_EXTERNAL_DATA == I2S_DOUT || IIC_EXTERNAL_DATA == I2S_MCLK ||
          IIC_EXTERNAL_CLK == I2S_BCLK || IIC_EXTERNAL_CLK == I2S_LRC || IIC_EXTERNAL_CLK == I2S_DOUT || IIC_EXTERNAL_CLK == I2S_MCLK)
      {
        Serial.printf("I2C pins conflict with audio pins, skipping...\r\n");
      }
      else
      {
        I2C_2.begin(IIC_EXTERNAL_DATA, IIC_EXTERNAL_CLK, IIC_EXTERNAL_DATA_FREQ);
        Serial.printf("OK\r\n");

        Serial.println();
        Serial.println("I2C scanner. Scanning ...");
        uint8_t count = 0;

#define MIN_I2C_DEVICE_ADDR 8
#define MAX_I2C_DEVICE_ADDR 120
        // for (uint8_t i = MIN_I2C_DEVICE_ADDR; i < MAX_I2C_DEVICE_ADDR; i++)
        for (uint8_t i = SSD1306_ADDRESS; i < SSD1306_ADDRESS + 1; i++)
        {
          I2C_2.beginTransmission(i);
          if (I2C_2.endTransmission() == 0)
          {
            Serial.printf("Found 0x%02x\r\n", i);
            if (i == SSD1306_ADDRESS)
            {
              foundSSD1306Display = true;
              display_ssd1306 = new Adafruit_SSD1306(_screen_width, _screen_height, &I2C_2, -1);
            }
          }
          else
          {
            // Serial.printf("Absent 0x%02x", i);
          }
        }
        Serial.printf("DONE\r\n");
      }
    }

    if (foundSSD1306Display)
    {
      Serial.printf("SSD1306 display init (0x%02x)...\\n", SSD1306_ADDRESS);
      // fonts see https://github.com/olikraus/u8g2/wiki/fntlist8
      // if (u8g2.begin())
      // {
      //   Serial.println(F("OK"));
      //   u8g2.setPowerSave(0);
      //   u8g2.clearBuffer();
      //   u8g2.setFont(u8g2_font_ncenB08_tr);
      //   u8g2.drawStr(0, 10, "Booting...");
      //   u8g2.setFont(u8g2_font_squeezed_r7_tr);
      //   u8g2.drawStr(0, 20, compile_date);
      //   u8g2.sendBuffer();
      //   u8g2.setFont(u8g2_font_ncenB08_tr);
      // }
      // else
      // {
      //   Serial.println(F("FAILED"));
      // }
      // #define SSD1306_EXTERNALVCC 0x01  ///< External display voltage source
      // #define SSD1306_SWITCHCAPVCC 0x02 ///< Gen. display voltage from 3.3V
      display_ssd1306->begin(SSD1306_SWITCHCAPVCC, SSD1306_ADDRESS);
      display_ssd1306->dim(false);
      // display.ssd1306_command(SSD1306_SETCONTRAST);
      // display.ssd1306_command(0xFF);

      display_ssd1306->clearDisplay();
      display_ssd1306->display();

      display_ssd1306->setTextColor(WHITE);
      display_ssd1306->setTextSize(2);
      display_ssd1306->setCursor(0, 0);
      display_ssd1306->println("Booting...");
      display_ssd1306->setTextSize(1);
      display_ssd1306->setCursor(0, _screen_height - 7);
      display_ssd1306->println(compile_date);
      display_ssd1306->display();
    }

    if (ENABLE_SD_CARD)
    {
      SPIClass *spi_onboardSD;
#if defined(DAC2USE_TLV320) || defined(ARDUINO_YB_ESP32S3_AMP_V3)
      spi_onboardSD = new SPIClass(FSPI);
#else
      spi_onboardSD = new SPIClass(SPI);
#endif

      Serial.printf("Starting SD Card on CS: %d SCK: %d, MISO: %d, MOSI: %d\r\n", SD_CS, SPI_SCK, SPI_MISO, SPI_MOSI);
      pinMode(SD_CS, OUTPUT);
      digitalWrite(SD_CS, HIGH);
      spi_onboardSD->begin(SPI_SCK, SPI_MISO, SPI_MOSI);
      spi_onboardSD->setFrequency(4 * (uint32_t)1000000);

      Serial.println(F("===== SD CARD INFO ====="));
      foundSDCard = SD.begin(SD_CS, *spi_onboardSD, 4 * 1000000);
      if (foundSDCard)
      {
        Serial.printf_P(PSTR("cardType:   %d\r\n"), SD.cardType());
        Serial.printf_P(PSTR("cardSize:   %lld\r\n"), SD.cardSize());
        Serial.printf_P(PSTR("totalBytes: %lld\r\n"), SD.totalBytes());
        Serial.printf_P(PSTR("usedBytes:  %lld\r\n"), SD.usedBytes());
        if (foundSSD1306Display)
        {
          // display_ssd1306->clearDisplay();
          // display_ssd1306->display();
          display_ssd1306->setTextColor(WHITE);
          display_ssd1306->setTextSize(1);
          display_ssd1306->setCursor(0, _screen_height - 16);
          uint32_t cardSizeMiB = static_cast<uint32_t>(SD.cardSize() >> 20);
          uint32_t cardSizeGb = (cardSizeMiB * 1000UL + 476837UL) / 953674UL;
          display_ssd1306->print("SD Found: ");
          display_ssd1306->print(cardSizeGb);
          display_ssd1306->println(" GB");
          display_ssd1306->display();
        }
      }
      else
      {
        Serial.println(F("SD Init failed."));
      }
    }
    else
    {
      Serial.println(F("SD Card support disabled."));
    }

    // Init and get the time
    if (TIMEZONE_STRING.length() > 0)
    {
      gmtOffset_sec = getUTCOffsetMinutes() * 60;
      daylightOffset_sec = 0; // getUTCOffsetMinutes includes DST
      // configTime(long gmtOffset_sec, int daylightOffset_sec
      configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
      Serial.printf("Time set up for %s with GMT offset: %d\r\n", TIMEZONE_STRING.c_str(), gmtOffset_sec);
    }
  } // configLoaded
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, PUT");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type");

  asyncWebServer.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
                    { 
                      static const size_t htmlContentLength = strlen_P(index_html);

                      request->send(200, "text/html", (uint8_t *)index_html, htmlContentLength); });
  asyncWebServer.on("/style.css", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
                      static const size_t cssContentLength = strlen_P(index_css);

                      request->send(200, "text/css", (uint8_t *)index_css, cssContentLength); });
  asyncWebServer.on("/config.json", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    // JsonObject root = configJSON.to<JsonObject>();
    serializeJsonPretty(configJSON, *response);
    request->send(response); });
  asyncWebServer.on("/config.json", HTTP_POST, [](AsyncWebServerRequest *request)
                    {
                int params = request->params();
                for (int i = 0; i < params; i++) {
                  const AsyncWebParameter* p = request->getParam(i);
                  Serial.printf("POST[%s]: %s\n", p->name().c_str(), p->value().c_str());
                  if (p->name() == "config") {
                    // if (validateJson(p->value())) {
                      DeserializationError dret = deserializeJson(configJSON, p->value());
                      if (dret == DeserializationError::Ok) {
                        if (LittleFS.begin(true)) {                            
                          File file = LittleFS.open(CONFIGFILENAME, "w", true);
                          if (file)
                          {
                            serializeJson(configJSON, file);
                            file.close();
                            Serial.printf("Config has been saved... Used: %d\r\n", LittleFS.usedBytes());
                          }
                          request->redirect("/config");
                          LittleFS.end();
                          return;
                        } else {
                          request->send(500, "text/html", "Could not mount LittleFS");
                          return;
                        }
                      }
                    // } 
                  }
                }
                request->send(500, "text/html", "Failed"); });
  asyncWebServer.on("/config", HTTP_GET, [](AsyncWebServerRequest *request)
                    { 
                char json[_MAX_JSONBUFFERSIZE];
                serializeJsonPretty(configJSON, json);
                request->send(200, "text/html", String() + "<html><body><form action=\"/config.json\" method=\"POST\"><textarea name=\"config\" cols=\"100\" rows=\"35\">" + json + "</textarea><br /><button>Save</button></form><br /><a href=\"/\">back</a></body></html>"); });

  asyncWebServer.on("/playpause", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
    request->send(200, "text/plain", "OK");
    actionPlayPause(); });
  asyncWebServer.on("/amp", HTTP_GET, [](AsyncWebServerRequest *request)
                    {  if (request->hasParam("enable")) {
                        int v = request->getParam("enable")->value().toInt();   
                        setAmpEnabled(v == 1);
                        request->send(200, "text/plain", "OK");
                        return;
                      }
                      request->send(200, "text/plain", "FAILED"); });
  asyncWebServer.on("/playurl", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
      if (request->hasParam("playurl")) {
        String url = request->getParam("playurl")->value();
        playUrl(url.c_str());
        request->send(200, "text/plain", "OK");
        return;
      }
      request->send(200, "text/plain", "FAILED"); });
  asyncWebServer.on("/playsd", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
                      if (!foundSDCard)
                      {
                        request->send(503, "text/plain", "SD card is disabled or unavailable");
                        return;
                      }

                      if (!request->hasParam("file"))
                      {
                        request->send(400, "text/plain", "Missing file path");
                        return;
                      }

                      String path = request->getParam("file")->value();
                      if (!isValidSdMp3Path(path))
                      {
                        request->send(400, "text/plain", "Invalid MP3 path");
                        return;
                      }

                      File sdFile = SD.open(path.c_str(), FILE_READ);
                      if (!sdFile || sdFile.isDirectory())
                      {
                        if (sdFile)
                        {
                          sdFile.close();
                        }
                        request->send(404, "text/plain", "MP3 file not found");
                        return;
                      }
                      sdFile.close();

#ifdef USE_ARDUINO_AUDIO_TOOLS
                      request->send(501, "text/plain", "SD playback is not supported by the AudioTools backend");
#else
                      if (!startSdPlayback(path))
                      {
                        request->send(500, "text/plain", "Failed to start SD playback");
                        return;
                      }
                      request->send(200, "text/plain", "OK");
#endif
                    });
  asyncWebServer.on("/volume", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
        if (request->hasParam("v")) {
          int v = request->getParam("v")->value().toInt();
          setVolume(v);
          request->send(200, "text/plain", "OK");   
          return;
        }
        request->send(200, "text/plain", "FAILED"); });
  asyncWebServer.on("/volup", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
    request->send(200, "text/plain", "OK");
    actionVolumeUp(); });
  asyncWebServer.on("/voldown", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
      request->send(200, "text/plain", "OK");
      actionVolumeDown(); });
  asyncWebServer.on("/reset", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
        request->send(200, "text/plain", "OK");
        ESP.restart(); });
#ifndef USE_ETHERNET
  asyncWebServer.on("/resetwifi", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
          request->send(200, "text/plain", "OK");
          
  AsyncWiFiManager wifiManager(&asyncWebServer, &dnsServer);
    wifiManager.resetSettings(); });

#endif // USE_ETHERNET
  asyncWebServer.on("/sd-content", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
                      if (!foundSDCard)
                      {
                        request->send(503, "application/json", "{\"error\":\"SD card is disabled or unavailable\"}");
                        return;
                      }

                      File root = SD.open("/");
                      if (!root || !root.isDirectory())
                      {
                        request->send(500, "application/json", "{\"error\":\"Unable to open SD card root directory\"}");
                        return;
                      }

                      JsonDocument responseJson;
                      JsonObject responseObject = responseJson.to<JsonObject>();
                      responseObject["totalBytes"] = SD.totalBytes();
                      responseObject["usedBytes"] = SD.usedBytes();
                      JsonArray directories = responseObject["directories"].to<JsonArray>();
                      JsonArray files = responseObject["files"].to<JsonArray>();
                      collectSdContent(root, directories, files);
                      root.close();

                      AsyncResponseStream *response = request->beginResponseStream("application/json");
                      serializeJsonPretty(responseJson, *response);
                      request->send(response); });

  asyncWebServer.on("/sd-upload", HTTP_POST, [](AsyncWebServerRequest *request)
                    {
                      SdUploadState *upload = static_cast<SdUploadState *>(request->_tempObject);
                      request->_tempObject = nullptr;
                      if (!foundSDCard)
                      {
                        char resumeUrl[sizeof(lastPlayedUrl)] = {0};
                        if (upload)
                        {
                          upload->file.close();
                          memcpy(resumeUrl, upload->resumeUrl, sizeof(resumeUrl));
                          delete upload;
                        }
                        request->send(503, "text/plain", "SD card is disabled or unavailable");
                        resumeWebStreamAfterSdUpload(resumeUrl);
                        return;
                      }
                      if (!upload)
                      {
                        request->send(400, "text/plain", "No file was uploaded");
                        return;
                      }

                      upload->file.close();
                      if (upload->status != 200)
                      {
                        if (upload->created)
                        {
                          SD.remove(upload->path.c_str());
                        }
                        request->send(upload->status, "text/plain",
                                      upload->errorMessage ? upload->errorMessage : "Upload failed");
                        resumeWebStreamAfterSdUpload(upload->resumeUrl);
                        delete upload;
                        return;
                      }

                      request->send(200, "text/plain", "Upload successful");
                      resumeWebStreamAfterSdUpload(upload->resumeUrl);
                      delete upload;
                    }, [](AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final)
                    {
                      SdUploadState *upload = static_cast<SdUploadState *>(request->_tempObject);
                      if (index == 0)
                      {
                        upload = new SdUploadState();
                        request->_tempObject = upload;
                        if (!upload)
                        {
                          return;
                        }

                        if (!foundSDCard)
                        {
                          upload->status = 503;
                          upload->errorMessage = "SD card is disabled or unavailable";
                        }
                        else if (filename.isEmpty() || filename.indexOf('/') >= 0 ||
                                 filename.indexOf('\\') >= 0 || filename == "." || filename == "..")
                        {
                          upload->status = 400;
                          upload->errorMessage = "Invalid filename";
                        }
                        else
                        {
                          String directoryPath = "/";
                          if (request->hasParam("path"))
                          {
                            directoryPath = request->getParam("path")->value();
                          }
                          if (!isValidSdPath(directoryPath))
                          {
                            upload->status = 400;
                            upload->errorMessage = "Invalid upload folder";
                          }
                          else
                          {
                            File directory = SD.open(directoryPath.c_str(), FILE_READ);
                            if (!directory || !directory.isDirectory())
                            {
                              upload->status = 404;
                              upload->errorMessage = "Upload folder not found";
                            }
                            else
                            {
                              directory.close();
                              upload->path = directoryPath == "/" ? "/" + filename : directoryPath + "/" + filename;
                              if (SD.exists(upload->path.c_str()))
                              {
                                upload->status = 409;
                                upload->errorMessage = "A file with that name already exists";
                              }
                              else
                              {
                                upload->file = SD.open(upload->path.c_str(), FILE_WRITE);
                                if (!upload->file || upload->file.isDirectory())
                                {
                                  upload->status = 500;
                                  upload->errorMessage = "Unable to create the file on the SD card";
                                  upload->file.close();
                                }
                                else
                                {
                                  upload->created = true;
                                  stopWebStreamForSdUpload(*upload);
                                }
                              }
                            }
                          }
                        }
                      }

                      if (!upload)
                      {
                        return;
                      }
                      errno = 0;
                      int writeError = 0;
                      size_t written = 0;
                      while (upload->status == 200 && written < len)
                      {
                        size_t bytesWritten = upload->file.write(data + written, len - written);
                        if (bytesWritten == 0)
                        {
                          writeError = errno;
                          break;
                        }
                        written += bytesWritten;
                      }
                      if (upload->status == 200 && written != len)
                      {
                        Serial.printf("SD upload write failed: %s, offset=%u, requested=%u, written=%u, errno=%d\r\n",
                                      upload->path.c_str(), static_cast<unsigned int>(index),
                                      static_cast<unsigned int>(len), static_cast<unsigned int>(written), writeError);
                        upload->status = 500;
                        upload->errorMessage = "Unable to write the complete file to the SD card";
                      }
                      if (final)
                      {
                        upload->file.close();
                      } });

  asyncWebServer.on("/sd-delete", HTTP_POST, [](AsyncWebServerRequest *request)
                    {
                      if (!foundSDCard)
                      {
                        request->send(503, "text/plain", "SD card is disabled or unavailable");
                        return;
                      }
                      if (!request->hasParam("file"))
                      {
                        request->send(400, "text/plain", "Missing file path");
                        return;
                      }

                      String path = request->getParam("file")->value();
                      if (!isValidSdPath(path) || path == "/")
                      {
                        request->send(400, "text/plain", "Invalid file path");
                        return;
                      }

                      File file = SD.open(path.c_str(), FILE_READ);
                      if (!file || file.isDirectory())
                      {
                        if (file)
                        {
                          file.close();
                        }
                        request->send(404, "text/plain", "File not found");
                        return;
                      }
                      file.close();
                      if (!SD.remove(path.c_str()))
                      {
                        request->send(500, "text/plain", "Unable to delete file");
                        return;
                      }
                      request->send(200, "text/plain", "File deleted"); });

  asyncWebServer.on("/sd-create-folder", HTTP_POST, [](AsyncWebServerRequest *request)
                    {
                      if (!foundSDCard)
                      {
                        request->send(503, "text/plain", "SD card is disabled or unavailable");
                        return;
                      }
                      if (!request->hasParam("name") || !request->hasParam("path"))
                      {
                        request->send(400, "text/plain", "Missing folder name or parent path");
                        return;
                      }

                      String name = request->getParam("name")->value();
                      String parentPath = request->getParam("path")->value();
                      if (name.isEmpty() || name == "." || name == ".." ||
                          name.indexOf('/') >= 0 || name.indexOf('\\') >= 0 ||
                          !isValidSdPath(parentPath))
                      {
                        request->send(400, "text/plain", "Invalid folder name or parent path");
                        return;
                      }

                      File parent = SD.open(parentPath.c_str(), FILE_READ);
                      if (!parent || !parent.isDirectory())
                      {
                        if (parent)
                        {
                          parent.close();
                        }
                        request->send(404, "text/plain", "Parent folder not found");
                        return;
                      }
                      parent.close();

                      String folderPath = parentPath == "/" ? "/" + name : parentPath + "/" + name;
                      if (SD.exists(folderPath.c_str()))
                      {
                        request->send(409, "text/plain", "A file or folder with that name already exists");
                        return;
                      }
                      if (!SD.mkdir(folderPath.c_str()))
                      {
                        request->send(500, "text/plain", "Unable to create folder on the SD card");
                        return;
                      }
                      request->send(200, "text/plain", "Folder created"); });

  asyncWebServer.on("/data.json", HTTP_GET, [](AsyncWebServerRequest *request)
                    {
                      JsonDocument responseJson;
                      // responseJson["lastPlayedUrl"] = lastPlayedUrl;
                      responseJson["lastPlayedStation"] = lastPlayedStation;
                      responseJson["rssi"] = WiFi.RSSI();
                      responseJson["hostname"] = WiFi.getHostname();
                      responseJson["SSID"] = WiFi.SSID();
                      responseJson["compile_date"] = compile_date;
                      responseJson["compile_file"] = __FILE__;                      
                      responseJson["sdk_version"] = ESP.getSdkVersion();
                      responseJson["FreeHeap"] = ESP.getFreeHeap();
                      responseJson["MinFreeHeap"] = ESP.getMinFreeHeap();
                      responseJson["FlashChipSize"] = ESP.getFlashChipSize();
                      responseJson["SketchSize"] = ESP.getSketchSize();
                      responseJson["FreeSketchSpace"] = ESP.getFreeSketchSpace();
#ifdef BOARD_HAS_PSRAM
                      responseJson["FreePsram"] = ESP.getFreePsram();
                      responseJson["MinFreePsram"] = ESP.getMinFreePsram();
#endif
                      // // Approximately 40 bytes per task should be sufficient.
                      // char* buff = (char*)malloc(uxTaskGetNumberOfTasks() * 42);
                      // vTaskList(buff);
                      // responseJson["TaskList"] = buff;  
                      // Serial.println(buff);
                      // free(buff);
                      // responseJson["TaskGetNumberOfTasks"] = uxTaskGetNumberOfTasks();
                      // responseJson["MAIN"]["StackHighWaterMark"] = uxTaskGetStackHighWaterMark(main_task_handle);
                      // responseJson["MAIN"]["TaskGetName"] = pcTaskGetName(main_task_handle);
                                              
                      if (LittleFS.begin(true)) {    
                        responseJson["LittleFSTotal"] = LittleFS.totalBytes();
                        responseJson["LittleFSUsed"] = LittleFS.usedBytes();
                        LittleFS.end();
                      }

                      if (GPIO_PA_EN_EXTERNAL != GPIO_NUM_NC)
                      {
                        responseJson["GPIO_PA_EN_EXTERNAL"] = digitalRead(GPIO_PA_EN_EXTERNAL);
                      }

                      responseJson["gmtOffset_sec"] = gmtOffset_sec;
                      responseJson["daylightOffset_sec"] = daylightOffset_sec;
#ifndef USE_ARDUINO_AUDIO_TOOLS
                      responseJson["VUlevel"] = getAudio().getVUlevel();
#endif
#ifdef DACNAME
                      responseJson["DAC"] = DACNAME;
#endif
                      if (foundSDCard)
                      {
                        responseJson["SD"]["cardType"] = SD.cardType();
                        responseJson["SD"]["cardSize"] = SD.cardSize(); 
                        responseJson["SD"]["totalBytes"] = SD.totalBytes();
                        responseJson["SD"]["usedBytes"] = SD.usedBytes();
                      }
    
                      responseJson["PIO_ENV"] = PIO_ENV;
                      responseJson["uptime"] = millis();
                      responseJson["resetReason"] = reason;
                      AsyncResponseStream *response = request->beginResponseStream("application/json");
                      serializeJsonPretty(responseJson, *response);
                      request->send(response); });

  asyncWebSocket.onEvent(onWebSocketEvent);
  asyncWebServer.addHandler(&asyncWebSocket);

  asyncWebServer.begin();

  Serial.printf_P(PSTR("Connected\r\nRSSI: "));
  Serial.print(WiFi.RSSI());
  Serial.print(" IP: ");
  Serial.print(WiFi.localIP());
  Serial.print(" Hostname: ");
  Serial.println(WiFi.getHostname());

  ElegantOTA.begin(&asyncWebServer); // Start ElegantOTA
  ElegantOTA.onStart(actionUpdateStarting);

  ArduinoOTA
      .onStart([]()
               {
        actionUpdateStarting();

        String type;
        if (ArduinoOTA.getCommand() == U_FLASH)
          type = "sketch";
        else  // U_SPIFFS
          type = "filesystem";

        // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS
        // using SPIFFS.end()
        Serial.println("Start updating " + type); })
      .onError([](ota_error_t error)
               {
        Serial.printf("Error[%u]: ", error);
        if (error == OTA_AUTH_ERROR)
          Serial.println("Auth Failed");
        else if (error == OTA_BEGIN_ERROR)
          Serial.println("Begin Failed");
        else if (error == OTA_CONNECT_ERROR)
          Serial.println("Connect Failed");
        else if (error == OTA_RECEIVE_ERROR)
          Serial.println("Receive Failed");
        else if (error == OTA_END_ERROR)
          Serial.println("End Failed"); });

  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total)
                        {
                          Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
                          if (foundSSD1306Display)
                          {
                            int mapped = map((progress / (total / 100)), 0, 100, 0, _screen_width);
                            
                            for (int y = _screen_height - 5; y < _screen_height - 1; y++)
                            {
                              display_ssd1306->drawLine(0, y, mapped, y, WHITE);
                              display_ssd1306->drawLine(mapped + 1, y, _screen_width - 1, y, BLACK);
                            }
                            display_ssd1306->drawLine(0, _screen_height - 1, _screen_width, _screen_height - 1, WHITE);
                            display_ssd1306->display();
                          } });
  ArduinoOTA.setHostname(WiFi.getHostname());
  //  ArduinoOTA.setPassword("secretPass");
  ArduinoOTA.begin();

  if (configLoaded)
  {

#ifndef DAC2USE_MAX98357A
#ifndef USE_ARDUINO_AUDIO_TOOLS
#ifdef DAC2USE_TLV320
    Serial.println("Configuring TLV320 DAC...");
    // borrowed from https://github.com/yellobyte/YB-ESP32-S3-DAC/blob/main/examples/PlatformIO/Play-Radio-Station/src/main.cpp
    // HW reset makes sure DAC chip is reset properly
    pinMode(TLV_RESET, OUTPUT);
    digitalWrite(TLV_RESET, LOW);
    delay(10);
    digitalWrite(TLV_RESET, HIGH);
    // TLV320DAC3101 Audio DAC initialization
    cfg.sample_frequency = 44100.0; // Hz, must be set
    cfg.dac_gain_left = 5.0;        // dB, defaults to 0dB when not set,
    cfg.dac_gain_right = 5.0;       // allowed range: -63.5...+24.0 dB

    if (!dac.initDAC(&cfg))
    {
      Serial.printf("Failed to initialize DAC: %s\r\n", dac.getLastError().c_str());
    }
    setVolume(volume);
    Serial.println("TLV320 DAC config done!");
#else  // DAC2USE_TLV320
    Serial.printf("Connect to DAC codec... ");
    while (!dac.begin(IIC_DATA, IIC_CLK))
    {
      Serial.printf("Failed!\n");
      delay(1000);
    }
    Serial.printf("OK\r\n");
#endif // DAC2USE_TLV320
#ifdef DAC2USE_ES8388
    Wire.beginTransmission(ES8388_I2C_ADDRESS);
    Wire.write(ES8388_DACCONTROL2_REGISTER);
    Wire.write(ES8388_DAC_MCLK_RATIO_128);
    if (Wire.endTransmission() != 0)
    {
      Serial.println("ERROR: Failed to set ES8388 DAC MCLK/Fs ratio to 128");
    }
    else
    {
      Serial.println("ES8388 DAC MCLK/Fs ratio set to 128");
    }
#endif
#endif
#endif

    setVolume(volume);

    //  ac.DumpRegisters();
#ifdef USE_ARDUINO_AUDIO_TOOLS

    AudioToolsLogger.begin(Serial, AudioToolsLogLevel::Warning);

    // // setup output
    if (GPIO_SPDIFF_OUTPUT != GPIO_NUM_NC)
    {
      Serial.printf("SPDIFF Setup...\r\n");
      // hardware similar to https://github.com/pschatzmann/ESP32-A2DP/discussions/137#discussioncomment-2261009
      auto spdifcfg = spdif.defaultConfig();
      spdifcfg.copyFrom(info);
      spdifcfg.buffer_size = 384;
      spdifcfg.buffer_count = 30;
      // spdifcfg.pin_bck = I2S_BCLK;
      // spdifcfg.pin_data_rx = I2S_GPIO_UNUSED;
      // spdifcfg.pin_mck = I2S_MCLK;
      // spdifcfg.pin_ws = I2S_LRC;
      spdifcfg.pin_data = GPIO_SPDIFF_OUTPUT;
      spdif.begin(spdifcfg);
      multiOutput.add(out2decSpdif);
      Serial.printf("SPDIFF Output set to: %d\r\n", GPIO_SPDIFF_OUTPUT);
    }
    else
    {
#ifndef I2S_BCLK
#define I2S_BCLK I2S_GPIO_UNUSED
#endif
#ifndef I2S_DOUT
#define I2S_DOUT I2S_GPIO_UNUSED
#endif
#ifndef I2S_MCLK
#define I2S_MCLK I2S_GPIO_UNUSED
#endif
#ifndef I2S_LRC
#define I2S_LRC I2S_GPIO_UNUSED
#endif
      // setup output
      if (I2S_BCLK != I2S_GPIO_UNUSED && I2S_DOUT != I2S_GPIO_UNUSED && I2S_MCLK != I2S_GPIO_UNUSED && I2S_LRC != I2S_GPIO_UNUSED)
      {
        auto cfg = i2s.defaultConfig(TX_MODE);
        cfg.pin_bck = I2S_BCLK;
        cfg.pin_data = I2S_DOUT;
        cfg.pin_data_rx = I2S_GPIO_UNUSED;
        cfg.pin_mck = I2S_MCLK;
        cfg.pin_ws = I2S_LRC;
        i2s.begin(cfg);
        multiOutput.add(outDeci2s);
      }
      else
      {
        Serial.println("No valid i2s Config - Not configuring any output...");
      }
    }

    multiOutput.add(outMetadata);

    // setup input
    // urlStream.begin("https://pschatzmann.github.io/Resources/audio/audio.mp3","audio/mp3");
    // urlStream.begin("http://regiocast.streamabc.net/regc-boblivesh-mp3-128-1782603?sABC=67n9s8n2%230%23q6osp9r5o1372rpon5s444s16o34pn4q%23fgernzf.enqvbobo.qr&aw_0_1st.playerid=streams.radiobob.de&amsparams=playerid:streams.radiobob.de;skey:1739192482", "audio/mp3");

    // setup metadata
    outMetadata.setCallback(printMetaData);
    // outMetadata.begin(urlStream.httpRequest());
    outMetadata.begin();

    // set up source
    // source.setTimeout(800);
    // urlStream.setTimeout(800);

    // setup player
    // begin is called from changestation
    // player.begin();

    // setup I2S based on sampling rate provided by decoder

    if (GPIO_SPDIFF_OUTPUT != GPIO_NUM_NC)
    {
      out2decSpdif.begin();
    }
    else
    {
      outDeci2s.begin();
    }
#else // --> not USE_ARDUINO_AUDIO_TOOLS
    // audio.setBufsize(64 * 1024); // buffer size in bytes
    getAudio().setAudioTaskCore(0); // 0 or 1 --> running your default setup() and loop() on Core 1 (APP_CPU),
    getAudio().forceMono(FORCE_MONO);
    if (!getAudio().setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT, I2S_MCLK))
    {
      Serial.println("ERROR: Failed to configure I2S output pins");
    }
    else
    {
      Serial.printf("I2S output pins set to: BCLK: %d LRC: %d DOUT: %d MCLK: %d\r\n", I2S_BCLK, I2S_LRC, I2S_DOUT, I2S_MCLK);
    }
    getAudio().setVolume(15); // 0...21
#endif

    // audio.connecttoFS(SD, "/320k_test.mp3");
    // audio.connecttoSD("/Banana Boat Song - Harry Belafonte.mp3");
    // audio.connecttohost("http://s1-webradio.antenne.de/oldie-antenne");
    // audio.connecttohost("https://live-bauerno.sharp-stream.com/radiorock_no_mp3?direct=true");
    // audio.connecttohost("http://dg-rbb-http-dus-dtag-cdn.cast.addradio.de/rbb/antennebrandenburg/live/mp3/128/stream.mp3");
    // audio.connecttospeech("Wenn die Hunde schlafen, kann der Wolf gut Schafe stehlen.", "de");

    if (ROTARY_ENCODER_A_CLK_PIN != GPIO_NUM_NC && ROTARY_ENCODER_B_DT_PIN != GPIO_NUM_NC)
    {
      rotaryEncoder.attachHalfQuad(ROTARY_ENCODER_B_DT_PIN, ROTARY_ENCODER_A_CLK_PIN);
      rotaryEncoder.setCount(0);
      Serial.printf("ROTARY_ENCODER A_CLK set to: %d B_DT: %d\r\n", ROTARY_ENCODER_A_CLK_PIN, ROTARY_ENCODER_B_DT_PIN);
    }

    if (ROTARY_ENCODER_BUTTON_PIN != GPIO_NUM_NC)
    {
      pinMode(ROTARY_ENCODER_BUTTON_PIN, INPUT_PULLUP);
      Serial.printf("ROTARY_ENCODER_BUTTON_PIN set to: %d mode: %d\r\n", ROTARY_ENCODER_BUTTON_PIN, INPUT_PULLUP);
    }

    if (GPIO_PA_EN_EXTERNAL != GPIO_NUM_NC)
    {
      pinMode(GPIO_PA_EN_EXTERNAL, GPIO_PA_EN_EXTERNAL_PIN_MODE);
      Serial.printf("GPIO_PA_EN_EXTERNAL set to: %d mode: %d active when: %d\r\n", GPIO_PA_EN_EXTERNAL, GPIO_PA_EN_EXTERNAL_PIN_MODE, GPIO_PA_EN_EXTERNAL_ACTIVE);
    }

    if (GPIO_RCSWITCH != GPIO_NUM_NC)
    {
      pinMode(GPIO_RCSWITCH, INPUT);
      rcSwitchReveiver.enableReceive(digitalPinToInterrupt(GPIO_RCSWITCH));
      Serial.printf("GPIO_RCSWITCH set to: %d\r\n", GPIO_RCSWITCH);
    }

    memset(lastPlayedUrl, sizeof(lastPlayedUrl), 0);
    memset(lastPlayedStreamTitle, sizeof(lastPlayedStreamTitle), 0);

    // playUrl("http://live-bauerno.sharp-stream.com/radiorock_no_mp3?direct=true");

    // after restart resume playing where we left
    if (currentStationNum < 0)
    {
      changeStationIndex(0);
    }
    else
    {
      int realStationNum = currentStationNum;
      currentStationNum = currentStationNum - 1;
      changeStationIndex(realStationNum);
    }

    if (GPIO_PA_EN != GPIO_NUM_NC)
    {
      // finally enable the amp
      setAmpEnabled(true);
      Serial.printf("Power amp enable GPIO %d = %d\r\n", GPIO_PA_EN, digitalRead(GPIO_PA_EN));
    }
  } // configLoaded
}

//-----------------------------------------------------------------------

void loop()
{
  // Serial.printf_P(PSTR("FreeHeap:          %3d\r\n"), ESP.getFreeHeap());

  ElegantOTA.loop();
  ArduinoOTA.handle();

  if (configLoaded)
  {
#ifdef USE_ARDUINO_AUDIO_TOOLS
    copier.copy();
#else  // USE_ARDUINO_AUDIO_TOOLS
    getAudio().loop();
    static unsigned long nextPlaybackTimeUpdate = 0;
    unsigned long now = millis();
    if (now - nextPlaybackTimeUpdate >= 1000)
    {
      nextPlaybackTimeUpdate = now;
      playbackPositionSeconds = getAudio().getAudioCurrentTime();
      playbackDurationSeconds = getAudio().getAudioFileDuration();
      asyncWebSocket.textAll("TIME\t" + String(playbackPositionSeconds) + "\t" + String(playbackDurationSeconds));
    }
    if (sdPlaybackFinished)
    {
      sdPlaybackFinished = false;
      if (currentSdFilePath[0] != '\0')
      {
        playNextSdMp3();
      }
    }
    vTaskDelay(1); // needed by ESP32-audioI2S lib
#endif // USE_ARDUINO_AUDIO_TOOLS
    // button3.loop();
    // button4.loop();
    // button5.loop();
    // button6.loop();
    if (foundSSD1306Display)
    {
      getLocalTime(&timeinfo);
      static uint8_t secondsWhenShown = timeinfo.tm_sec;
      if (secondsWhenShown != timeinfo.tm_sec)
      {
        secondsWhenShown = timeinfo.tm_sec;
        drawDisplay();
      }
    }

    if (GPIO_PA_EN_EXTERNAL != GPIO_NUM_NC)
    {
      if ((digitalRead(GPIO_PA_EN_EXTERNAL) != GPIO_PA_EN_EXTERNAL_ACTIVE))
      {
        setAmpEnabled(false);
      }
    }

    if (GPIO_RCSWITCH != GPIO_NUM_NC)
    {
      if (rcSwitchReveiver.available())
      {
        // Serial.printf("%lu RC switch recevied: %d\r\n", millis(), rcSwitchReveiver.getReceivedValue());
        // only recevie signals every 400ms as most RC remotes send a burst of signals 3 times within 300ms
        if (lastRcSwitchReceived + 400 < millis())
        {
          lastRcSwitchReceived = millis();

          if (rcSwitchReveiver.getReceivedValue() == RCSWITCH_VOLDOWN)
          {
            actionVolumeDown();
          }
          else if (rcSwitchReveiver.getReceivedValue() == RCSWITCH_VOLUP)
          {
            actionVolumeUp();
          }
          else if (rcSwitchReveiver.getReceivedValue() == RCSWITCH_NEXTSTATION)
          {
            changeStationIndex(currentStationNum + 1, true); // wrap
          }
          else
          {
            Serial.printf("Unknown RC switch value: %d\r\n", rcSwitchReveiver.getReceivedValue());
            Serial.print("Received ");
            Serial.print(rcSwitchReveiver.getReceivedValue());
            Serial.print(" / ");
            Serial.print(rcSwitchReveiver.getReceivedBitlength());
            Serial.print("bit ");
            Serial.print("Protocol: ");
            Serial.println(rcSwitchReveiver.getReceivedProtocol());
          }
        }

        rcSwitchReveiver.resetAvailable();
      }
    }

    if (nextMetaDataRetrieve && (long)(millis() - nextMetaDataRetrieve) >= 0)
    {
      nextMetaDataRetrieve = millis() + 30000;
      getStationMetaDataInfo();
    }

    if (ROTARY_ENCODER_A_CLK_PIN != GPIO_NUM_NC && ROTARY_ENCODER_A_CLK_PIN != GPIO_NUM_NC)
    {
      int64_t val = rotaryEncoder.getCount();
      bool rotaryPressed = false;
      if (ROTARY_ENCODER_BUTTON_PIN != GPIO_NUM_NC)
      {
        // pullup enabled, so level LOW is pressed
        rotaryPressed = digitalRead(ROTARY_ENCODER_BUTTON_PIN) == LOW;
      }
      if (val)
      {
        // Serial.printf("encoder: %s %ld\r\n", rotaryPressed ? "T" : "F", val);
        rotaryEncoder.clearCount();
        if (rotaryPressed)
        {
          if (currentSdFilePath[0] != '\0')
          {
            changeSdTrackBy(val);
          }
          else
          {
            changeStationIndex(currentStationNum + val);
          }
        }
        else
        {
          setVolume(volume + val);
        }
      }
    }

    if (ROTARY_ENCODER_BUTTON_PIN != GPIO_NUM_NC)
    {
      static bool buttonReading = HIGH;
      static bool buttonStableState = HIGH;
      static unsigned long buttonLastChange = 0;
      static unsigned long firstClickAt = 0;
      static bool firstClickPending = false;
      static bool rotaryStartedSdPlayback = false;
      static char previousStationUrl[sizeof(lastPlayedUrl)];
      const unsigned long debounceMs = 30;
      const unsigned long doubleClickMs = 500;
      bool reading = digitalRead(ROTARY_ENCODER_BUTTON_PIN);
      unsigned long now = millis();

      if (reading != buttonReading)
      {
        buttonReading = reading;
        buttonLastChange = now;
      }
      if (now - buttonLastChange >= debounceMs && buttonStableState != buttonReading)
      {
        buttonStableState = buttonReading;
        if (buttonStableState == LOW)
        {
          if (firstClickPending && now - firstClickAt <= doubleClickMs)
          {
            firstClickPending = false;
            if (rotaryStartedSdPlayback)
            {
              rotaryStartedSdPlayback = false;
              playUrl(previousStationUrl);
            }
            else
            {
              bool hasPreviousStation = lastPlayedUrl[0] &&
                                        strncmp(lastPlayedUrl, "SD: ", 4) != 0;
              if (hasPreviousStation)
              {
                snprintf(previousStationUrl, sizeof(previousStationUrl), "%s", lastPlayedUrl);
              }
              rotaryStartedSdPlayback = playFirstSdMp3() && hasPreviousStation;
            }
          }
          else
          {
            firstClickPending = true;
            firstClickAt = now;
          }
        }
      }
      if (firstClickPending && now - firstClickAt > doubleClickMs)
      {
        firstClickPending = false;
      }
    }
  }
}

// optional
void audio_info(const char *info)
{
  Serial.print("info        ");
  Serial.println(info);

  String infoStr(info);
  infoStr.toLowerCase();
  if (infoStr.startsWith("streamurl="))
  {
    asyncWebSocket.textAll("AINF\t" + String(info));

    // experimental fetching of audio data like radio rock norge does not encapsulate the data into the stream
    // audio_info("StreamUrl='https://listenapi.planetradio.co.uk/api9.2/eventdata/292929585'");
    if (1 == 1)
    {
      String url = String(info + 11);
      url = url.substring(0, url.length() - 1);
      // Serial.print("Trying to get audio meta data from: ");
      // Serial.println(url.c_str());

      HTTPClient http;
      // WiFiClient newClient;
      if (http.begin(url))
      {
        int httpCode = http.GET();
        if (httpCode > 0)
        {
          // HTTP header has been send and Server response header has been handled
          // Serial.printf("[HTTP] GET... code: %d\n", httpCode);

          // file found at server
          if (httpCode == HTTP_CODE_OK)
          {
            String payload = http.getString();
            // Serial.println(payload);
            JsonDocument doc;
            DeserializationError derr = deserializeJson(doc, payload);
            if (derr == DeserializationError::Ok)
            {
              if (doc["eventType"].is<String>() && doc["eventSongArtist"].is<String>() && doc["eventSongTitle"].is<String>())
              {
                if (doc["eventType"].as<String>() == "Song")
                {
                  // Serial.println(doc["eventType"].as<String>());
                  // Serial.println(doc["eventSongArtist"].as<String>());
                  // Serial.println(doc["eventSongTitle"].as<String>());
                  sprintf(lastPlayedStreamTitle, "%s - %s", doc["eventSongArtist"].as<String>().c_str(), doc["eventSongTitle"].as<String>().c_str());
                  // Serial.println(lastPlayedStreamTitle);
                  audio_showstreamtitle(lastPlayedStreamTitle);
                }
                else
                {
                  Serial.printf("eventType is not Song...\r\n");
                }
              }
              else
              {
                Serial.printf("eventType || eventSongArtist || eventSongTitle not set\r\n");
              }
            }
            else
            {
              Serial.printf("DeserializationError: %d\r\n", derr);
            }
          }
        }
        else
        {
          Serial.printf("[HTTP] GET... failed, error: %s\n", http.errorToString(httpCode).c_str());
        }
      }
      else
      {
        Serial.printf("[HTTP] begin... failed\r\n");
      }
    }
  }
}
void audio_id3data(const char *info)
{ // id3 metadata
  Serial.print("id3data     ");
  Serial.println(info);

  asyncWebSocket.textAll("AID3\t" + String(info));

  const char *value = nullptr;
  char *destination = nullptr;
  size_t destinationSize = 0;
  if (strncmp(info, "Artist:", 7) == 0)
  {
    value = info + 7;
    destination = id3Artist;
    destinationSize = sizeof(id3Artist);
  }
  else if (strncmp(info, "Title:", 6) == 0)
  {
    value = info + 6;
    destination = id3Title;
    destinationSize = sizeof(id3Title);
  }

  if (value != nullptr)
  {
    while (*value == ' ' || *value == '\t')
    {
      value++;
    }
    snprintf(destination, destinationSize, "%s", value);

    if (id3Artist[0] != '\0' && id3Title[0] != '\0')
    {
      char streamTitle[sizeof(lastPlayedStreamTitle)];
      snprintf(streamTitle, sizeof(streamTitle), "%s - %s", id3Artist, id3Title);
      audio_showstreamtitle(streamTitle);
    }
  }
}
void audio_eof_mp3(const char *info)
{ // end of file
  Serial.printf("eof_mp3 %s\r\n", info);

  asyncWebSocket.textAll("AEM3\t" + String(info));
  if (currentSdFilePath[0] != '\0')
  {
    sdPlaybackFinished = true;
  }
}
void audio_showstation(const char *info)
{
  Serial.printf("station %s\r\n", info);
  strncpy(lastPlayedStation, info, sizeof(lastPlayedStation));
  asyncWebSocket.textAll("ASTA\t" + String(lastPlayedStation));

  drawDisplay();
}
void audio_showstreamtitle(const char *info)
{
  Serial.printf("streamtitle %s\r\n", info);
  strncpy(lastPlayedStreamTitle, info, sizeof(lastPlayedStreamTitle));
  asyncWebSocket.textAll("ASTT\t" + String(lastPlayedStreamTitle));

  drawDisplay();
}
void audio_bitrate(const char *info)
{
  Serial.printf("bitrate %s\r\n", info);
}
void audio_commercial(const char *info)
{ // duration in sec
  Serial.printf("commercial %s\r\n", info);
}
void audio_icyurl(const char *info)
{ // homepage
  Serial.printf("icyurl %s\r\n", info);
}
void audio_lasthost(const char *info)
{ // stream URL played
  Serial.printf("lasthost %s\r\n", info);
}
void audio_eof_speech(const char *info)
{
  Serial.printf("eof_speech %s\r\n", info);
}