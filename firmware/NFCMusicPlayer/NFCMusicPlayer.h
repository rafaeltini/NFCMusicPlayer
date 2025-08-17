//================================================================================================
// LIBRARIES
//================================================================================================
#include <Audio.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include <MFRC522v2.h>
#include <MFRC522DriverSPI.h>
#include <MFRC522DriverPinSimple.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebSrv.h>
#include <ArduinoJson.h>
#include <AsyncJson.h>
#include <List.hpp>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

//================================================================================================
// PIN DEFINITIONS
//================================================================================================
// SD Card Module (HSPI)
#define SD_CS	        7   // Chip Select
#define SD_SCK	        8   // Serial Clock
#define SD_MOSI	        3   // Master Out Slave In
#define SD_MISO	        46  // Master In Slave Out

// RC522 NFC Reader (VSPI)
#define RC522_CS        10  // Chip Select (SDA)
#define RC522_SCK       12  // Serial Clock
#define RC522_MOSI      11  // Master Out Slave In
#define RC522_MISO      13  // Master In Slave Out
#define RC522_RST       9   // Reset

// MAX98357A I2S Amplifier
#define I2S_BCLK        5   // Bit Clock
#define I2S_LRC	        6   // Left/Right Clock
#define I2S_DOUT        4   // Data Out

// Unused PINs from original configuration
//#define PLAY_LED        2
//#define STATUS_LED      4
//#define VOLUME_PIN      34
//#define BATTERY_PIN     35

//================================================================================================
// CONFIGURATION & CONSTANTS
//================================================================================================
#define NFC_READ_INTERVAL   2000          // Time between NFC reads in milliseconds
#define MAX_SLOTS           20            // Max number of tag-song mappings
#define MAPPINGS_FILE       "/mappings.txt" // File on SD card to store mappings
#define MUSIC_FOLDER        "/music"      // Folder on SD card where music files are stored
#define WEBUI_FOLDER        "/web/"       // Folder on SD card for web server files

// WiFi Access Point Configuration
#define AP_SSID             "NFCMusicPlayer"
#define AP_PASSWORD         "MyMusicPlayer"

//================================================================================================
// DATA STRUCTURES
//================================================================================================
// Struct to hold a mapping between a NFC tag ID and a song filename
typedef struct {
  String tagid;
  String song;
} mapping;
List<mapping> mappings; // List to store all mappings from the SD card

//================================================================================================
// GLOBAL OBJECTS
//================================================================================================
// HSPI bus for the SD Card
SPIClass sd_spi(HSPI);

// MFRC522 NFC Reader Objects
// The MFRC522v2 library uses a driver-based approach.
// We use the default SPI bus (VSPI) for the NFC reader.
MFRC522DriverPinSimple nfc_ss(RC522_CS);
MFRC522DriverSPI nfc_driver{nfc_ss};
MFRC522 nfc{nfc_driver};

// Audio library object
Audio audio;

// Asynchronous Web Server object on port 80
AsyncWebServer server(80);

//================================================================================================
// GLOBAL VARIABLES
//================================================================================================
TaskHandle_t nfcTaskHandler;  // Handle for the FreeRTOS NFC task
String tagID;                 // Stores the ID of the last scanned tag
bool nfcPresent = false;      // Flag to indicate if a tag is currently present
bool playing = false;         // Flag to indicate if audio is currently playing
long lastReadTime = -1;       // Stores the time of the last NFC read attempt

// Volume control variables (disabled)
//long volumeSamplesSum = 0;
//int volumeSamples = 0;
//int currentVolume = 10;
