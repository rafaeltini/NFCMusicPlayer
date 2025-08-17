#include "NFCMusicPlayer.h"

//================================================================================================
// SETUP FUNCTION - Runs once on startup
//================================================================================================
void setup() {

  //----------------------------------------------------------------------------------------------
  // Basic Initialization
  //----------------------------------------------------------------------------------------------
  Serial.begin(115200);
  Serial.println("NFCMusicPlayer starting...");
  Serial.println();

  // Disable brownout detector
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.println("- Brownout disabled");

  //----------------------------------------------------------------------------------------------
  // Hardware Initialization
  //----------------------------------------------------------------------------------------------
  // Configure basic PINs (commented out as they are not used in this config)
  //pinMode(STATUS_LED, OUTPUT);
  //pinMode(PLAY_LED, OUTPUT);
  //pinMode(VOLUME_PIN, INPUT);

  // Reset the RC522 module
  pinMode(RC522_RST, OUTPUT);
  digitalWrite(RC522_RST, HIGH); // Keep it out of reset
  Serial.println("- PINs configured");

  // Init SPI for RC522 (VSPI, the default SPI bus)
  SPI.begin(RC522_SCK, RC522_MISO, RC522_MOSI);
  nfc.PCD_Init();
  Serial.println("- RC522 board configured");

  // Init SPI for SD card (HSPI, a separate bus)
  sd_spi.begin(SD_SCK, SD_MISO, SD_MOSI);
  if (!SD.begin(SD_CS, sd_spi, 80000000)) {
    Serial.println("! Unable to mount SD card");
    while(1) {
      // Keep device in a loop to indicate a critical error
      delay(2000);
    }
  }
  uint64_t cardSize = SD.cardSize() / (1024 * 1024);
  Serial.printf("- SD card OK, size: %lluMB\n", cardSize);

  //----------------------------------------------------------------------------------------------
  // Application Logic Initialization
  //----------------------------------------------------------------------------------------------
  // Load tag-to-song mappings from the SD card
  readMappings();
  Serial.println("- Mappings loaded from SD card");

  // Configure and start WiFi Access Point
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("- AccessPoint running: ");
  Serial.println(IP);

  // Configure and start the web server for configuration
  initWebserver();
  Serial.println("- Webserver running");

  // Configure the I2S Audio library
  audio.setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audio.setVolume(21); // Set a default volume (0-21), as hardware volume control is disabled
  audio.setTone(10, 0, 0);
  Serial.println("- Audio library OK");

  // Start the dedicated FreeRTOS task for reading NFC tags
  xTaskCreate(nfcTaskCode, "nfcTask", 10000, NULL, tskIDLE_PRIORITY, &nfcTaskHandler);
  Serial.println("- NFC task created");

  //----------------------------------------------------------------------------------------------
  // Finalization
  //----------------------------------------------------------------------------------------------
  Serial.println();
  Serial.println("...NFCMusicPlayer READY :)");
}

//================================================================================================
// MAIN LOOP - Runs repeatedly
//================================================================================================
void loop() {
  // The audio library requires its loop() function to be called regularly
  audio.loop();

  // Volume reading logic is disabled in this configuration
}

//================================================================================================
// NFC TASK (FreeRTOS)
//================================================================================================
// This task runs in the background to continuously check for NFC tags.
void nfcTaskCode(void * pvParameters) {
  for(;;) {
    // Check for a tag every NFC_READ_INTERVAL milliseconds
    if(millis() - lastReadTime > NFC_READ_INTERVAL) {
    
      // Look for new cards
      if (nfc.PICC_IsNewCardPresent() && nfc.PICC_ReadCardSerial()) {
        nfcPresent = true;

        // Convert the UID to a colon-separated hex string
        tagID = "";
        for (byte i = 0; i < nfc.uid.size; i++) {
          if(nfc.uid.uidByte[i] < 0x10) tagID += "0";
          tagID += String(nfc.uid.uidByte[i], HEX);
          if (i < nfc.uid.size - 1) tagID += ":";
        }
        tagID.toUpperCase();

        // Halt PICC and stop crypto to allow the tag to be released
        nfc.PICC_HaltA();
        nfc.PCD_StopCrypto1();

        Serial.printf("Tag found, %S\n", tagID.c_str());       

        // If no song is currently playing, find the mapping and start playing
        if(!playing) {
          for(int i = 0; i < mappings.getSize(); i++) {
            if(tagID.equals(mappings[i].tagid)) {
              char songPath[255];
              sprintf(songPath, "%s/%s", MUSIC_FOLDER, mappings[i].song.c_str());
              Serial.printf("Tag found, playing %s\n", songPath);
              audio.connecttoFS(SD, songPath);
              playing = true;
              break;
            }
          }
        }
      } else {
        // If no tag is found, and a song was playing, stop it.
        nfcPresent = false;
        if(playing) {
          Serial.println("Tag not found, stop playing");
          audio.stopSong();
          playing = false;
        }
      }
      lastReadTime = millis();
    }
  }
}

//================================================================================================
// AUDIO CALLBACKS
//================================================================================================
// This function is called by the audio library when a song finishes playing.
void audio_eof_mp3(const char *info){
    Serial.println("End of song");
    playing = false;
}
