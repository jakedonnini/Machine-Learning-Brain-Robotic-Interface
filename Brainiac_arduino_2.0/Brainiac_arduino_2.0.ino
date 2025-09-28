#include <Arduino.h>
#include <TensorFlowLite.h>
// #include <TensorFlowLite_ESP32.h>
#include <tensorflow/lite/micro/all_ops_resolver.h>
#include <tensorflow/lite/micro/micro_error_reporter.h>
#include <tensorflow/lite/micro/micro_interpreter.h>
#include <tensorflow/lite/schema/schema_generated.h>
#include "model.h" // Include your TFLite model file here
#include <math.h>

#define TF_LITE_DISABLE_TESTING

#define SAMPLE_RATE 1000        // Sampling rate in Hz
#define NUM_FFT_SAMPLES 50      // Number of samples per FFT window
#define NUM_FREQUENCY_BINS 25   // Number of frequency bins
#define NUM_TIME_STEPS 5        // Number of time steps in the spectrogram
#define kSpectrogramSize NUM_FREQUENCY_BINS * NUM_TIME_STEPS

extern "C" void DebugLog(const char* message) {
    Serial.println(message);  // Forward the log to Serial
}

// Pins for LEDs
const int ledLeft = 2;
const int ledRight = 3;
const int ledForward = 4;

// TensorFlow Lite Micro globals
const int tensorArenaSize = 8 * 1024; // Adjust based on model size
uint8_t tensorArena[tensorArenaSize];
tflite::MicroInterpreter* interpreter = nullptr;
// global variables used for TensorFlow Lite (Micro)
tflite::MicroErrorReporter tflErrorReporter;

// Input and output tensors
const tflite::Model* tflModel = nullptr;
TfLiteTensor* input;
TfLiteTensor* output;

// Buffers for ADC and FFT
float adcBuffer[NUM_FFT_SAMPLES];
float spectrogram[kSpectrogramSize];

// Constants for Hann window
float hannWindow[NUM_FFT_SAMPLES];

// Forward declarations
void setupLEDs();
void setupTFModel();
void computeHannWindow();
void performFFT(float* input, float* output, int size);
void computeSpectrogram(float* adcData, float* spectrogram);
void classifyAndAct();

// Function to initialize LEDs
void setupLEDs() {
  pinMode(ledLeft, OUTPUT);
  pinMode(ledRight, OUTPUT);
  pinMode(ledForward, OUTPUT);
  digitalWrite(ledLeft, LOW);
  digitalWrite(ledRight, LOW);
  digitalWrite(ledForward, LOW);
}

// Function to initialize TensorFlow Lite
void setupTFModel() {
  static tflite::MicroMutableOpResolver<5> resolver;
  resolver.AddConv2D();
  resolver.AddFullyConnected();
  resolver.AddSoftmax();
  resolver.AddRelu();
  resolver.AddReshape();


  // get the TFL representation of the model byte array
  tflModel = tflite::GetModel(g_model);
  // if (tflModel->version() != TFLITE_SCHEMA_VERSION) {
  //   Serial.println("Model schema mismatch!");
  //   while (1);
  // }

  // Create an interpreter to run the model
  interpreter = new tflite::MicroInterpreter(tflModel, resolver, tensorArena, tensorArenaSize, &tflErrorReporter);


  if (interpreter->AllocateTensors() != kTfLiteOk) {
    Serial.println("Failed to allocate tensors!");
    while (1);
  }

  input = interpreter->input(0);
  output = interpreter->output(0);

  if (input->dims->size != 4 || input->dims->data[1] != NUM_FREQUENCY_BINS ||
      input->dims->data[2] != NUM_TIME_STEPS || input->dims->data[3] != 1) {
    Serial.println("Input tensor dimensions do not match spectrogram shape!");
    while (1);
  }
}

// Generate Hann window coefficients
void computeHannWindow() {
  for (int i = 0; i < NUM_FFT_SAMPLES; i++) {
    hannWindow[i] = 0.5 * (1 - cos(2 * PI * i / (NUM_FFT_SAMPLES - 1)));
  }
}

// Perform FFT on input data (naive implementation)
void performFFT(float* input, float* output, int size) {
  for (int k = 0; k < NUM_FREQUENCY_BINS; k++) {
    float real = 0;
    float imag = 0;
    for (int n = 0; n < size; n++) {
      float angle = 2 * PI * k * n / size;
      real += input[n] * cos(angle);
      imag -= input[n] * sin(angle);
    }
    // Store the magnitude of the FFT
    output[k] = sqrt(real * real + imag * imag);
  }
}

// Compute the spectrogram from ADC data
void computeSpectrogram(float* adcData, float* spectrogram) {
  float windowedData[NUM_FFT_SAMPLES];
  float fftOutput[NUM_FREQUENCY_BINS];

  for (int t = 0; t < NUM_TIME_STEPS; t++) {
    // Copy a segment of ADC data
    for (int i = 0; i < NUM_FFT_SAMPLES; i++) {
      windowedData[i] = adcData[t * NUM_FFT_SAMPLES + i] * hannWindow[i];
    }

    // Perform FFT and store in the spectrogram
    performFFT(windowedData, fftOutput, NUM_FFT_SAMPLES);
    for (int i = 0; i < NUM_FREQUENCY_BINS; i++) {
      spectrogram[t * NUM_FREQUENCY_BINS + i] = fftOutput[i];
    }
  }
}

// Classify the spectrogram and control LEDs
void classifyAndAct() {
  if (interpreter->Invoke() != kTfLiteOk) {
    Serial.println("Model inference failed!");
    return;
  }

  // Parse output and debug
  Serial.println("Parsing output...");
  int predictedIndex = -1;
  float maxValue = -1;
  for (int i = 0; i < output->dims->data[1]; i++) {
    Serial.print("Output[");
    Serial.print(i);
    Serial.print("] = ");
    Serial.println(output->data.f[i]);
    if (output->data.f[i] > maxValue) {
      maxValue = output->data.f[i];
      predictedIndex = i;
    }
  }
  Serial.print("Predicted index: ");
  Serial.println(predictedIndex);

  // Turn off all LEDs
  digitalWrite(ledLeft, LOW);
  digitalWrite(ledRight, LOW);
  digitalWrite(ledForward, LOW);

  // Turn on the corresponding LED
  if (predictedIndex == 0) {
    Serial.println("Classified as: LEFT");
    digitalWrite(ledLeft, HIGH);
  } else if (predictedIndex == 1) {
    Serial.println("Classified as: RIGHT");
    digitalWrite(ledRight, HIGH);
  } else if (predictedIndex == 2) {
    Serial.println("Classified as: FORWARD");
    digitalWrite(ledForward, HIGH);
  } else {
    Serial.println("Classification result unknown.");
  }

}

void setup() {
  Serial.begin(115200);
  setupLEDs();
  setupTFModel();
  computeHannWindow();
}

void loop() {
  // Collect ADC data for spectrogram
  Serial.println("Reading ADC data...");
  for (int i = 0; i < NUM_FFT_SAMPLES * NUM_TIME_STEPS; i++) {
    if (i >= sizeof(adcBuffer) / sizeof(adcBuffer[0])) {
      break; // Prevent out-of-bounds access
    }
    adcBuffer[i] = analogRead(A0) / 1024.0; // Normalize ADC values
    delayMicroseconds(1000000 / SAMPLE_RATE); // Sampling delay
  }
  Serial.println("ADC data collected.");

  // Compute the spectrogram
  Serial.println("Generating spectrogram...");
  computeSpectrogram(adcBuffer, spectrogram);
  Serial.println("Spectrogram generated.");

  // Copy spectrogram to TensorFlow Lite input tensor
  Serial.println("Copying spectrogram into input tensor...");
  for (int i = 0; i < kSpectrogramSize; i++) {
    input->data.f[i] = spectrogram[i];
  }

  // Perform inference and control LEDs
  classifyAndAct();
}
