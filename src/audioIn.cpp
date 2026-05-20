// #include <Arduino.h>
// #include <Audio.h>
// #include <SD.h>

// AudioPlaySdWav           playWav;
// AudioOutputI2S           out1;

// // Define Tone Detectors for the 7 notes in the D1-D2 range
// AudioAnalyzeToneDetect   detD1, detE1, detF1, detG1, detA1, detB1, detC2, detD2;

// // Connections: Map playWav to all detectors and the output
// AudioConnection          p1(playWav, 0, detD1, 0);
// AudioConnection          p2(playWav, 0, detE1, 0);
// AudioConnection          p3(playWav, 0, detF1, 0);
// AudioConnection          p4(playWav, 0, detG1, 0);
// AudioConnection          p5(playWav, 0, detA1, 0);
// AudioConnection          p6(playWav, 0, detB1, 0);
// AudioConnection          p7(playWav, 0, detC2, 0);
// AudioConnection          p8(playWav, 0, detD2, 0);
// AudioConnection          pOut(playWav, 0, out1, 0);

// String selectFileFromSD();
// String currentFile = "";

// struct Note { 
//   const char* name; 
//   float freq; 
//   AudioAnalyzeToneDetect* detector; 
// };

// // Scale dictionary mapped to the detector objects
// Note scale[] = {
//   {"D1",  36.71, &detD1}, {"E1",  41.20, &detE1}, {"F1",  43.65, &detF1},
//   {"G1",  49.00, &detG1}, {"A1",  55.00, &detA1}, {"B1",  61.74, &detB1},
//   {"C2",  65.41, &detC2}, {"D2",  73.42, &detD2}
// };

// void setup() {
//   Serial.begin(9600);
//   AudioMemory(40); 
//   SD.begin(BUILTIN_SDCARD);

//   // currentFile = selectFileFromSD();

//   // Initialize Detectors
//   // We use 15 cycles for lower frequency precision (36Hz waves are long!)
//   for (auto& n : scale) {
//     n.detector->frequency(n.freq, 10);
//   }

//   // if (currentFile != "") playWav.play(currentFile.c_str());
//   playWav.play("chords.wav");
// }

// void loop() {
//   // if (!playWav.isPlaying() && currentFile != "") {
//   if (!playWav.isPlaying()) {
//     playWav.play("chords.wav");
//   }

//   // Scanning our "Filter Bank"
//   float maxVal = 0;
//   const char* detectedNote = "None";

//   for (auto& n : scale) {
//     if (n.detector->available()) {
//       float val = n.detector->read();
//       if (val > maxVal) {
//         maxVal = val;
//         detectedNote = n.name;
//       }
//     }
//   }

//   // Only report if we have a strong match (threshold 0.15)
//   if (maxVal > 0.15) {
//     Serial.printf("Bass Fundamental: %s | Strength: %0.3f\n", detectedNote, maxVal);
//     delay(100); // Slow down serial spam
//   } else {
//     Serial.printf("%s | Strength: %0.3f\n", detectedNote, maxVal);
//   }
// }

// // Your existing file picker remains unchanged
// String selectFileFromSD() {
//   File root = SD.open("/");
//   String files[20];
//   int fileCount = 0;
//   Serial.println("\n---- Files on SD Card ------");
//   while (true) {
//     File entry = root.openNextFile();
//     if (!entry) break;
//     if (!entry.isDirectory()){
//       files[fileCount] = entry.name();
//       Serial.printf("%d: %s\n", fileCount, files[fileCount].c_str());
//       fileCount++;
//     }
//     entry.close();
//     if (fileCount >= 20) break;
//   }
//   if (fileCount == 0) return "";
//   Serial.println("Enter audio file number:");
//   while (Serial.available() == 0) delay(10);
//   int choice = Serial.parseInt();
//   while(Serial.available()) Serial.read();
//   return (choice >= 0 && choice < fileCount) ? files[choice] : "";
// }