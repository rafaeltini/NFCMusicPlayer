//================================================================================================
// WEBSERVER SETUP
//================================================================================================
/**
 * @brief Initializes and configures the asynchronous web server and its API endpoints.
 */
void initWebserver() {

  //----------------------------------------------------------------------------------------------
  // Serve Static Files
  //----------------------------------------------------------------------------------------------
  // Serve the web UI files (HTML, CSS, JS) from the SD card
  server.serveStatic("/", SD, WEBUI_FOLDER).setDefaultFile("index.html");
  
  //----------------------------------------------------------------------------------------------
  // API Endpoint: GET /tagid
  //----------------------------------------------------------------------------------------------
  // Returns the ID of the currently present NFC tag, or an empty string if no tag is found.
  server.on("/tagid", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    StaticJsonDocument<100> doc;
    if(nfcPresent) doc["tagid"] = tagID;
    else doc["tagid"] = "";
    serializeJson(doc, *response);
    request->send(response);
  });

  //----------------------------------------------------------------------------------------------
  // API Endpoint: GET /songs
  //----------------------------------------------------------------------------------------------
  // Returns a JSON array of all song filenames found in the /music folder on the SD card.
  server.on("/songs", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    StaticJsonDocument<1000> songDoc;
    File musicFolder = SD.open(MUSIC_FOLDER);
    if(musicFolder) {
      File musicFile = musicFolder.openNextFile();
      while(musicFile) {
        if(!musicFile.isDirectory()) {
          songDoc.add(String(musicFile.name()));
        }
        musicFile = musicFolder.openNextFile();
      }
    }
    serializeJson(songDoc, *response);
    request->send(response);
  });

  //----------------------------------------------------------------------------------------------
  // API Endpoint: GET /mappings
  //----------------------------------------------------------------------------------------------
  // Returns a JSON array of all current tag-to-song mappings.
  server.on("/mappings", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncResponseStream *response = request->beginResponseStream("application/json");
    StaticJsonDocument<1000> mappingDoc;
    for(int i = 0; i < mappings.getSize(); i++) {
      JsonObject mappingObject = mappingDoc.createNestedObject();
      mappingObject["tagid"] = mappings[i].tagid;
      mappingObject["song"] = mappings[i].song;
    }
    serializeJson(mappingDoc, *response);
    request->send(response);
  });

  //----------------------------------------------------------------------------------------------
  // API Endpoint: POST /addmapping
  //----------------------------------------------------------------------------------------------
  // Adds a new tag-to-song mapping. Expects a JSON body like: {"tagid":"...", "song":"..."}
  AsyncCallbackJsonWebHandler* addmappingHandler = new AsyncCallbackJsonWebHandler("/addmapping", [](AsyncWebServerRequest *request, JsonVariant &json) {
    AsyncResponseStream *response = request->beginResponseStream("application/json");    
    StaticJsonDocument<100> doc; 
    JsonObject jsonObj = json.as<JsonObject>();

    doc["result"] = "NOSPACE"; // Default to no space available
    if(mappings.getSize() < MAX_SLOTS) {
      mapping newMapping;
      newMapping.tagid = jsonObj["tagid"].as<String>();
      newMapping.song = jsonObj["song"].as<String>();
      mappings.add(newMapping);
      saveMappings(); // Save changes to SD card
      doc["result"] = "OK";  
    }

    serializeJson(doc, *response);
    request->send(response);
  });
  server.addHandler(addmappingHandler);

  //----------------------------------------------------------------------------------------------
  // API Endpoint: POST /delmapping
  //----------------------------------------------------------------------------------------------
  // Deletes a mapping by its tag ID. Expects a JSON body like: {"tagid":"..."}
  AsyncCallbackJsonWebHandler* delmappingHandler = new AsyncCallbackJsonWebHandler("/delmapping", [](AsyncWebServerRequest *request, JsonVariant &json) {
    AsyncResponseStream *response = request->beginResponseStream("application/json");    
    StaticJsonDocument<100> doc;  
    JsonObject jsonObj = json.as<JsonObject>();
    String delTagID = jsonObj["tagid"].as<String>();

    doc["result"] = "NOTFOUND"; // Default to not found
    for(int i = 0; i < mappings.getSize(); i++) {
      if(delTagID.equals(mappings[i].tagid)) {
        mappings.remove(i);
        saveMappings(); // Save changes to SD card
        doc["result"] = "OK";
        break; // Exit loop once found and removed
      }
    }

    serializeJson(doc, *response);
    request->send(response);
  });
  server.addHandler(delmappingHandler);

  //----------------------------------------------------------------------------------------------
  // Start Server
  //----------------------------------------------------------------------------------------------
  server.begin();
}