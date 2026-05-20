// #include <Arduino.h>
// #include <Audio.h>
// #include <SD.h>

// AudioPlaySdWav           playWav;
// AudioAnalyzeFFT1024      fft; 
// AudioOutputI2S           out1; 
// AudioConnection          patchCord1(playWav, 0, fft, 0);
// AudioConnection          patchCord2(playWav, 0, out1, 0);

// String selectFileFromSD();

// struct Note { const char* name; float freq; };
// Note scale[] = {
//   {"C2", 65.41}, {"C#2", 69.30}, {"D2", 73.42}, {"D#2", 77.78}, {"E2", 82.41}, {"F2", 87.31}, 
//   {"F#2", 92.50}, {"G2", 98.00}, {"G#2", 103.83}, {"A2", 110.00}, {"A#2", 116.54}, {"B2", 123.47},
//   {"C3", 130.81}, {"C#3", 138.59}, {"D3", 146.83}, {"D#3", 155.56}, {"E3", 164.81}, {"F3", 174.61}, 
//   {"F#3", 185.00}, {"G3", 196.00}, {"G#3", 207.65}, {"A3", 220.00}, {"A#3", 233.08}, {"B3", 246.94},
//   {"C4", 261.63}, {"C#4", 277.18}, {"D4", 293.66}, {"D#4", 311.13}, {"E4", 329.63}
// };

// void setup() {
//   Serial.begin(9600);
//   AudioMemory(30); 
//   SD.begin(BUILTIN_SDCARD);
//   String sample = selectFileFromSD();
//   playWav.play("chords.wav");
// }

// void loop() {
//   if (!playWav.isPlaying()) playWav.play("chords.wav");

//   if (fft.available()) {
//     int peakBin = -1;
//     float maxVal = 0;

//     // Scan for the first significant peak (the Root)
//     // We start at bin 1 to avoid DC noise
//     for (int i = 1; i < 100; i++) { 
//       float v = fft.read(i);
//       // Ensure it's a peak: louder than neighbors and crosses threshold
//       if (v > 0.015 && v > fft.read(i-1) && v > fft.read(i+1)) {
//         peakBin = i;
//         maxVal = v;
//         break; 
//       }
//     }

//     if (peakBin != -1) {
//       // QUADRATIC INTERPOLATION
//       float alpha = fft.read(peakBin - 1);
//       float beta  = fft.read(peakBin);
//       float gamma = fft.read(peakBin + 1);

//       // Parabolic peak fitting formula
//       float p = 0.5 * (alpha - gamma) / (alpha - 2.0 * beta + gamma);
      
//       // Calculate true frequency (BinWidth for 1024 is ~43.066Hz)
//       float binWidth = 44100.0 / 1024.0;
//       float preciseFreq = (peakBin + p) * binWidth;

//       // Map to Nearest Note
//       const char* noteName = "Unknown";
//       float minDiff = 999.0;
//       for (auto& n : scale) {
//         float diff = abs(preciseFreq - n.freq);
//         if (diff < minDiff) {
//           minDiff = diff;
//           noteName = n.name;
//         }
//       }

//       Serial.printf("Root: %s | Precise Freq: %0.2f Hz | Confidence: %0.3f\n", noteName, preciseFreq, maxVal);
//     }
//   }
// }

// String selectFileFromSD(){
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

//   if (fileCount == 0) {
//     Serial.println("No Files Found.");
//     return "";
//   }

//   Serial.println("Enter audio file number:");

//   while (Serial.available() == 0) {
//     delay(10); 
//   }

//   int choice = Serial.parseInt();
  
//   // Clear the serial buffer of any leftover \r or \n
//   while(Serial.available()) Serial.read();

//   if (choice >= 0 && choice < fileCount) {
//     return files[choice];
//   } else {
//     Serial.println("Invalid selection.");
//     return "";
//   }
// }


// #include <Arduino.h>
// #include <Audio.h>
// #include <SD.h>
// #include <SPI.h>

// // Audio Objects
// AudioPlaySdWav           playWav;
// AudioAnalyzeFFT1024      fft;
// AudioOutputI2S           out1;      // Keep this to "clock" the library
// AudioConnection          patchCord1(playWav, 0, fft, 0);
// AudioConnection          patchCord2(playWav, 0, out1, 0);

// // Tunable parameters
// const float NOISE_THRESHOLD = 0.02; // Ignore bins with volume lower than this
// const int START_BIN = 1;            // Skip bin 0 (DC offset/low rumble)

// struct Note {
//   const char* name;
//   float freq;
// };

// const char* findNearestNote(float detectedFreq);

// // Simplified table for root note detection
// Note chromaticScale[] = {
//   {"C2", 65.41}, {"C#2", 69.30}, {"D2", 73.42}, {"D#2", 77.78}, {"E2", 82.41}, {"F2", 87.31}, 
//   {"F#2", 92.50}, {"G2", 98.00}, {"G#2", 103.83}, {"A2", 110.00}, {"A#2", 116.54}, {"B2", 123.47},
//   {"C3", 130.81}, {"C#3", 138.59}, {"D3", 146.83}, {"D#3", 155.56}, {"E3", 164.81}, {"F3", 174.61}, 
//   {"F#3", 185.00}, {"G3", 196.00}, {"G#3", 207.65}, {"A3", 220.00}, {"A#3", 233.08}, {"B3", 246.94},
//   {"C4", 261.63}, {"C#4", 277.18}, {"D4", 293.66}, {"D#4", 311.13}, {"E4", 329.63}
// };

// void setup() {
//   Serial.begin(9600);
//   while (!Serial && millis() < 3000);

//   AudioMemory(40); // FFT is memory intensive

//   if (!(SD.begin(BUILTIN_SDCARD))) {
//     while (1) { Serial.println("SD Fail"); delay(1000); }
//   }

//   Serial.println("Analyzing Chord WAV for Root Note...");
//   playWav.play("pianosample.wav"); 
// }

// void loop() {
//   if (!playWav.isPlaying()) {
//     playWav.play("pianosample.wav");
//     delay(10);
//   }

//   if (fft.available()) {
//     int rootBin = -1;
//     float maxVal = 0;

//     // Scan from low to high to find the FIRST major peak (The Root)
//     for (int i = START_BIN; i < 200; i++) { // Only check up to ~8.6kHz
//       float val = fft.read(i);

//       if (val > NOISE_THRESHOLD) {
//         // We found a peak! 
//         // We check if it's a local maximum (higher than its neighbors)
//         if (val > fft.read(i-1) && val > fft.read(i+1)) {
//            rootBin = i;
//            maxVal = val;
//            break; // Stop at the first (lowest) peak found
//         }
//       }
//     }

//     if (rootBin != -1) {
//       float freq = rootBin * 43.06; // Calculate center frequency of the bin
//       Serial.printf("Detected Root Frequency: %0.2f Hz (%s) | Strength: %0.3f\n", freq, findNearestNote(freq), maxVal);
//       Serial.printf(findNearestNote(freq));
//     }
//   }
// }

// const char* findNearestNote(float detectedFreq) {
//   int totalNotes = sizeof(chromaticScale) / sizeof(chromaticScale[0]);
//   float minDiff = 9999.0;
//   int bestMatch = 0;

//   for (int i = 0; i < totalNotes; i++) {
//     float diff = abs(detectedFreq - chromaticScale[i].freq);
//     if (diff < minDiff) {
//       minDiff = diff;
//       bestMatch = i;
//     }
//   }
//   return chromaticScale[bestMatch].name;
// }

// #include <Arduino.h>
// #include <Audio.h>
// #include <SD.h>
// #include <SPI.h>

// AudioPlaySdWav           playWav;
// AudioAnalyzeNoteFrequency notefreq;
// AudioOutputI2S           out1; 
// AudioConnection          patchCord1(playWav, 0, notefreq, 0);
// AudioConnection          patchCord2(playWav, 0, out1, 0); 

// void setup() {
//   Serial.begin(9600);
//   pinMode(LED_BUILTIN, OUTPUT);
//   while (!Serial && millis() < 3000);

//   AudioMemory(30); // Increased memory for safety

//   if (!(SD.begin(BUILTIN_SDCARD))){
//     while (1) {
//       digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
//       delay(100); // RAPID BLINK = SD FAIL
//     }
//   }

//   notefreq.begin(0.15); 
  
//   // Hardcode a filename for a moment to skip the serial input logic
//   // Replace "test.wav" with your actual filename for a "clean" test
//   if (playWav.play("sample.wav")) {
//       Serial.println("File found and starting...");
//   } else {
//       Serial.println("File NOT found or format incorrect!");
//   }
// }

// void loop() {
//   static unsigned long lastCheck = 0;

//   // 1. HEARTBEAT: Blink slowly if the code is at least looping
//   if (millis() - lastCheck > 500) {
//     digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    
//     // 2. INTERNAL STATE PRINTING
//     Serial.print("Playing: "); Serial.print(playWav.isPlaying());
//     Serial.print(" | Memory Peak: "); Serial.print(AudioMemoryUsageMax());
//     Serial.print(" | Prob: "); Serial.println(notefreq.probability());
    
//     lastCheck = millis();
//   }

//   // 3. THE ACTUAL DATA CHECK
//   if (notefreq.available()) {
//     float freq = notefreq.read();
//     float prob = notefreq.probability();
    
//     // DEBUG: Print EVERYTHING, even low confidence
//     Serial.printf(">>> DATA FOUND! Freq: %0.2f Prob: %0.2f\n", freq, prob);
//   }
// }

// // #include <Arduino.h>
// // #include <Audio.h>
// // #include <SD.h>
// // #include <SPI.h>

// // // --- Audio Configuration ---
// // AudioPlaySdWav           playWav;
// // AudioAnalyzeNoteFrequency notefreq;
// // AudioOutputI2S           out1;      // Even if not used, this "clocks" the system
// // AudioConnection          patchCord1(playWav, 0, notefreq, 0);
// // AudioConnection          patchCord2(playWav, 0, out1, 0); // Mandatory dummy connection

// // String selectFileFromSD();
// // bool played;
// // void setup() {
// //   Serial.begin(9600);
// //   pinMode(LED_BUILTIN, OUTPUT);

// //   // Give the serial monitor time to open
// //   while (!Serial && millis() < 3000);

// //   // Requirement for Audio Library
// //   AudioMemory(20);

// //   if (!(SD.begin(BUILTIN_SDCARD))){
// //     while (1) {
// //       Serial.println("No SD Card found");
// //       delay(3000);
// //     }
// //   }

// //   notefreq.begin(0.15); 
  
// //   Serial.println("System Ready.");
// //   String sample = selectFileFromSD();
// //   if (sample != "") {
// //     Serial.print("Playing: ");
// //     Serial.println(sample);
// //     playWav.play(sample.c_str());
// //   }
// // }

// // void loop() {
// //   // If the file finishes, restart it automatically
// //   // (Or call selectFileFromSD() here if you want to pick a new one every time)
// //   digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));

// //   if (!playWav.isPlaying()) {
// //     playWav.play(playWav.isPlaying() ? "" : "sample.wav"); // Placeholder logic
// //     // To keep it simple for now, let's just toggle the LED when it's done
// //     // digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
// //   }

// //   if (notefreq.available()) {
// //     float freq = notefreq.read();
// //     float prob = notefreq.probability();

// //     if (prob > 0.90) {
// //       Serial.printf("Pitch: %0.2f Hz | Confidence: %0.2f\n", freq, prob);
// //     }
// //     if (prob > 0.3) {
// //       Serial.printf("Pitch: %0.2f Hz | Confidence: %0.2f\n", freq, prob);
// //     }
// //   }
// // }

// // String selectFileFromSD(){
// //   File root = SD.open("/");
// //   String files[20];
// //   int fileCount = 0;

// //   Serial.println("\n---- Files on SD Card ------");

// //   while (true) {
// //     File entry = root.openNextFile();
// //     if (!entry) break;
// //     if (!entry.isDirectory()){
// //       files[fileCount] = entry.name();
// //       Serial.printf("%d: %s\n", fileCount, files[fileCount].c_str());
// //       fileCount++;
// //     }
// //     entry.close();
// //     if (fileCount >= 20) break;
// //   }

// //   if (fileCount == 0) {
// //     Serial.println("No Files Found.");
// //     return "";
// //   }

// //   Serial.println("Enter audio file number:");

// //   while (Serial.available() == 0) {
// //     delay(10); 
// //   }

// //   int choice = Serial.parseInt();
  
// //   // Clear the serial buffer of any leftover \r or \n
// //   while(Serial.available()) Serial.read();

// //   if (choice >= 0 && choice < fileCount) {
// //     return files[choice];
// //   } else {
// //     Serial.println("Invalid selection.");
// //     return "";
// //   }
// // }