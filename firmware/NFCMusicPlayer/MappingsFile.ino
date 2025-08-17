//================================================================================================
// SD CARD MAPPING FILE FUNCTIONS
//================================================================================================

/**
 * @brief Reads the tag-to-song mappings from the mappings.txt file on the SD card.
 * Each line in the file should be in the format: TAG_ID|song_filename.mp3
 */
void readMappings() {
  File file = SD.open(MAPPINGS_FILE, FILE_READ);
  if(file) {
    while(file.available()) {
      String line = file.readStringUntil('\n');
      String loadedTagID = line.substring(0, line.indexOf('|'));
      String loadedSong = line.substring(line.indexOf('|') + 1);

      mapping loadedMapping;
      loadedMapping.tagid = loadedTagID;
      loadedMapping.song = loadedSong;
      mappings.add(loadedMapping);
    }
    file.close(); // Close the file after reading
  }
}

/**
 * @brief Saves the current list of mappings back to the mappings.txt file on the SD card.
 * This will overwrite the existing file.
 */
void saveMappings() {
  File file = SD.open(MAPPINGS_FILE, FILE_WRITE);
  if(file) {   
    for(int i = 0; i < mappings.getSize(); i++) {
      file.print(mappings[i].tagid);
      file.print('|');
      file.print(mappings[i].song);
      file.print('\n');
    }
    file.close();
  }
}