
#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>

// GUItool: begin automatically generated code
AudioSynthWaveform       floating_note;      //xy=144,310
AudioSynthNoiseWhite     noise1;         //xy=159,370
AudioSynthWaveform       highfifth; //xy=198,444
AudioSynthWaveform       lowfifth;      //xy=251,266
AudioSynthWaveformSine   root_note;          //xy=325,586
AudioSynthWaveform       sub_octave;      //xy=330,685
AudioMixer4              mixer1;         //xy=462,315
AudioSynthNoiseWhite     smooth_random;         //xy=512,455
AudioMixer4              mixer2; //xy=520,600
AudioAmplifier           atten1; //xy=632,250
AudioAmplifier           atten2;           //xy=713,600
AudioFilterStateVariable bandpass;        //xy=797,365
AudioFilterStateVariable lowpass;        //xy=800,461
AudioEffectEnvelope      envelope1;      //xy=946,263
AudioEffectEnvelope      envelope2; //xy=977,538
AudioMixer4              mixer3; //xy=1114,434
AudioEffectFreeverbStereo reverb;     //xy=1183,321
AudioOutputUSB           usb1;           //xy=1347,212
AudioConnection          patchCord1(floating_note, 0, mixer1, 1);
AudioConnection          patchCord2(noise1, 0, mixer1, 2);
AudioConnection          patchCord3(highfifth, 0, mixer1, 3);
AudioConnection          patchCord4(lowfifth, 0, mixer1, 0);
AudioConnection          patchCord5(root_note, 0, mixer2, 0);
AudioConnection          patchCord6(sub_octave, 0, mixer2, 1);
AudioConnection          patchCord7(mixer1, atten1);
AudioConnection          patchCord8(smooth_random, 0, bandpass, 1);
AudioConnection          patchCord9(mixer2, atten2);
AudioConnection          patchCord10(atten1, 0, bandpass, 0);
AudioConnection          patchCord11(atten2, 0, lowpass, 0);
AudioConnection          patchCord12(bandpass, 0, envelope1, 0);
AudioConnection          patchCord13(lowpass, 0, envelope2, 0);
AudioConnection          patchCord14(envelope1, 0, mixer3, 0);
AudioConnection          patchCord15(envelope2, 0, mixer3, 1);
AudioConnection          patchCord16(mixer3, reverb);
AudioConnection          patchCord17(reverb, 0, usb1, 0);
AudioConnection          patchCord18(reverb, 1, usb1, 1);

String selectFileFromSD();

struct Note { const char* name; float freq; };


Note scaleC[] = {
  {"C2", 65.41},  {"D2", 73.42},  {"E2", 82.41}, {"F2", 87.31}, 
  {"G2", 98.00},  {"A2", 110.00}, {"B2", 123.47},
  {"C3", 130.81},{"D3", 146.83},  {"E3", 164.81}, {"F3", 174.61}, 
  {"G3", 196.00},  {"A3", 220.00},  {"B3", 246.94},
  {"C4", 261.63},  {"D4", 293.66},  {"E4", 329.63}, {"F4", 349.23}, 
   {"G4", 392.00},  {"A4", 440.00},  {"B4", 493.88},
  {"C5", 523.25},  {"D5", 587.33},  {"E5", 659.25}, {"F5", 698.46}, 
   {"G5", 783.99},  {"A5", 880.00},  {"B5", 987.77},
  {"C6", 1046.50}
};
int scaleSize = sizeof(scaleC) / sizeof(scaleC[0]); 

int intervals [] = {7,7,7,7,7,7,7};
int intervalSize = sizeof(intervals) / sizeof(intervals[0]);

elapsedMillis noteTimer;
bool isNoteActive = false;
int currentRoot = 7; // Defaults to C3


void playNoteAtIndex(int index);
void handleSerialMenu();
void printMenu();


void setup() {
  Serial.begin(9600);
 AudioMemory(80);

  // ==========================================
  // 1. UPPER HARMONICS & AIR (Mixer 1 Path)
  // ==========================================
  
  floating_note.begin(WAVEFORM_SINE); // A soft sine floating above the chord
  floating_note.amplitude(0.4);
  
  lowfifth.begin(WAVEFORM_SQUARE); // 
  lowfifth.amplitude(0.1);
  
  highfifth.begin(WAVEFORM_TRIANGLE); // Triangle is smoother than a saw for high pitches
  highfifth.amplitude(0.4);
  
  noise1.amplitude(0.15); // "Air" - keep this incredibly quiet!

  mixer1.gain(0, 0.2); // lowfifth
  mixer1.gain(1, 0.4); // floating_note
  mixer1.gain(2, 0.3); // noise1
  mixer1.gain(3, 0.6); // highfifth

  atten1.gain(1.0); // Master volume for the upper layer

  // Filter for the high layer
  bandpass.frequency(200); 
  bandpass.resonance(1.6); // Just a slight peak to give it character
  
  // The "Analog Drift" FM Modulator
  // Keep this extremely low (0.01 to 0.05). If it's too loud, the filter will 
  // scream with harsh audio-rate noise.
  smooth_random.amplitude(0.05); 

  // Slow, sweeping high-frequency envelope
  envelope1.attack(2500); // 2.5 seconds to fade in
  envelope1.hold(0);
  envelope1.decay(1500);
  envelope1.sustain(0.7);
  envelope1.release(4000); // Massive 4-second tail


  // ==========================================
  // 2. FOUNDATION & SUB (Mixer 2 Path)
  // ==========================================

  root_note.amplitude(0.3); // AudioSynthWaveformSine doesn't need .begin(WAVEFORM_...)
  
  sub_octave.begin(WAVEFORM_TRIANGLE);
  sub_octave.amplitude(0.3); // Squares are aggressively loud, turn it down

  mixer2.gain(0, 0.6); // Root sine
  mixer2.gain(1, 0.4); // Square sub
  
  atten2.gain(0.8); // Master volume for the low layer

  // Filter for the sub/root layer (assuming you fixed the patch to output 0!)
  lowpass.frequency(200); // Cut off all highs so it stays purely warm
  lowpass.resonance(2.1); // Flat response, no squelch

  // Faster bass envelope to ground the chord before the highs swell in
  envelope2.attack(800);  // Less than 1 second to hit
  envelope2.hold(500);
  envelope2.decay(1000);
  envelope2.sustain(0.9);
  envelope2.release(3500);


  // ==========================================
  // 3. FINAL MIX & SPACE
  // ==========================================

  mixer3.gain(0, 0.7); // Upper harmonics
  mixer3.gain(1, 0.5); // Bass foundation (slightly louder to ensure warmth)
  
  reverb.roomsize(0.85); // Huge cathedral space
  reverb.damping(0.4);   // Absorb some high frequencies in the reverb tail
  
  // Wait briefly for Serial Monitor to open and display menu
  delay(1000);
  printMenu();
}



// Find the biggest interval to ensure we never jump off the end
int largestInterval = 7; 
int maxRoot = scaleSize - largestInterval - 1; 
int root = 0;

void loop() {
  // Check for incoming serial commands continuously
  handleSerialMenu();


  // Non-blocking state machine for note durations
  if (isNoteActive) {
    if (noteTimer >= 1000) { // After 1000ms, trigger release phase
      envelope1.noteOff();
      envelope2.noteOff();
      isNoteActive = false;
      noteTimer = 0; // Reset timer to track the resting phase if needed
    }
  }

}

void handleSerialMenu() {
  if (Serial.available() > 0) {
    char rc = Serial.read();
    
    // Ignore newline or carriage return characters
    if (rc == '\n' || rc == '\r') return;

    int targetIndex = -1;

    // Map keys a-k (or A-K) to elements 7 through 14 (C3 to C4) in scaleC
    switch (tolower(rc)) {
      case 'a': targetIndex = 7;  break; // C3
      case 's': targetIndex = 8;  break; // D3
      case 'd': targetIndex = 9;  break; // E3
      case 'f': targetIndex = 10; break; // F3
      case 'g': targetIndex = 11; break; // G3
      case 'h': targetIndex = 12; break; // A3
      case 'j': targetIndex = 13; break; // B3
      case 'k': targetIndex = 14; break; // C4
      case '?': printMenu();      return;
      default:
        Serial.printf("Unknown key '%c'. Press '?' to view menu.\n", rc);
        return;
    }

    if (targetIndex != -1) {
      playNoteAtIndex(targetIndex);
    }
  }
}

void playNoteAtIndex(int rootIndex) {
  currentRoot = rootIndex;
  int currentInterval = intervals[currentRoot % intervalSize];
  

  float lfoOffset = sin(millis() * 0.001) * 0.005;
  float dynamicMultiplierUp   = 1.004 + lfoOffset;
  float dynamicMultiplierDown = 0.996 - lfoOffset;

  // Safety check to prevent reading out of array bounds
  if (currentRoot + currentInterval >= scaleSize) {
    currentInterval = 0; 
  }



  // Update frequencies
  sub_octave.frequency(scaleC[currentRoot - 7].freq);
  root_note.frequency(scaleC[currentRoot].freq);
  floating_note.frequency(scaleC[currentRoot + 1].freq * dynamicMultiplierDown);
  lowfifth.frequency(scaleC[currentRoot -3].freq );
  highfifth.frequency(scaleC[currentRoot + 4].freq * dynamicMultiplierUp);

  Serial.printf("\n[Key Triggered] Playing: %s | Interval Note: %s\n", 
                scaleC[currentRoot].name, 
                scaleC[currentRoot + currentInterval].name);

  // Trigger the envelope
  envelope1.noteOn();
  envelope2.noteOn();
  isNoteActive = true;
  noteTimer = 0; // Reset the clock for this note
}

void printMenu() {
  Serial.println("\n--- Teensy Synth Serial Control ---");
  Serial.println("Press keys 'a' through 'k' to trigger notes:");
  Serial.println("  [a] -> C3  |  [s] -> D3  |  [d] -> E3  |  [f] -> F3");
  Serial.println("  [g] -> G3  |  [h] -> A3  |  [j] -> B3  |  [k] -> C4");
  Serial.println("  [?] -> Print this menu again");
  Serial.println("-----------------------------------");
}


// Note scale[] = {
//   {"C2", 65.41}, {"C#2", 69.30}, {"D2", 73.42}, {"D#2", 77.78}, {"E2", 82.41}, {"F2", 87.31}, 
//   {"F#2", 92.50}, {"G2", 98.00}, {"G#2", 103.83}, {"A2", 110.00}, {"A#2", 116.54}, {"B2", 123.47},
//   {"C3", 130.81}, {"C#3", 138.59}, {"D3", 146.83}, {"D#3", 155.56}, {"E3", 164.81}, {"F3", 174.61}, 
//   {"F#3", 185.00}, {"G3", 196.00}, {"G#3", 207.65}, {"A3", 220.00}, {"A#3", 233.08}, {"B3", 246.94},
//   {"C4", 261.63}, {"C#4", 277.18}, {"D4", 293.66}, {"D#4", 311.13}, {"E4", 329.63}, {"F4", 349.23}, 
//   {"F#4", 369.99}, {"G4", 392.00}, {"G#4", 415.30}, {"A4", 440.00}, {"A#4", 466.16}, {"B4", 493.88},
//   {"C5", 523.25}, {"C#5", 554.37}, {"D5", 587.33}, {"D#5", 622.25}, {"E5", 659.25}, {"F5", 698.46}, 
//   {"F#5", 739.99}, {"G5", 783.99}, {"G#5", 830.61}, {"A5", 880.00}, {"A#5", 932.33}, {"B5", 987.77},
//   {"C6", 1046.50}
// };