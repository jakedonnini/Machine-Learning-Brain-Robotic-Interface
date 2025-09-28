#define FILTER_SIZE 4  // Number of samples in the running average

const int adcPin = A0;            // ADC pin for continuous signal reading
const int button1Pin = 10;        // Pin for Button 1
const int button2Pin = 12;        // Pin for Button 2
const int button3Pin = 8;         // Pin for Button 3
const int led1Pin = 4;            // LED for Label 1 Green
const int led2Pin = 3;            // LED for Label 2 Red 
const int led3Pin = 5;            // LED for Label 3 Blue

int label = 0;                    // Current label
unsigned long labelTimestamp = 0; // Timestamp for 2-second window
const unsigned long labelDuration = 100; // 2 seconds

void setup() {
  Serial.begin(9600);             // Initialize serial communication

  analogReadResolution(12);       // Set ADC to maximum resolution (12-bit)

  // Set buttons as input with internal pull-up resistors
  pinMode(button1Pin, INPUT);
  pinMode(button2Pin, INPUT);
  pinMode(button3Pin, INPUT);

  // Set LEDs as output
  pinMode(led1Pin, OUTPUT);
  pinMode(led2Pin, OUTPUT);
  pinMode(led3Pin, OUTPUT);
}

void loop() {
  // Read ADC value at 12-bit resolution
  int adcValue = analogRead(adcPin);

  // Handle label setting
  if (label == 0) { // Only check buttons if no label is active
    if (digitalRead(button1Pin) == LOW) {
      setLabel(1);
    } else if (digitalRead(button2Pin) == LOW) {
      setLabel(2);
    } else if (digitalRead(button3Pin) == LOW) {
      setLabel(3);
    }
  } else {
    // Check if the 2-second window has expired
    if (millis() - labelTimestamp >= labelDuration) {
      clearLabel();
    }
  }

  // Send ADC value and label over serial
  if (label != 0) {
    Serial.print("ADC: ");
    Serial.print(runningAverageFilter(adcValue)); // add averaging filter
    Serial.print(" Label: ");
    Serial.println(label);
  }

  delay(10); // Adjust delay to control data transmission rate
}

int runningAverageFilter(int new_sample) {
  static int samples[FILTER_SIZE] = {0}; // Circular buffer for storing recent samples
  static int index = 0;                 // Current index in the buffer
  static long sum = 0;                  // Running sum of the samples

  // Subtract the oldest value from the sum
  sum -= samples[index];

  // Replace it with the new value
  samples[index] = new_sample;

  // Add the new value to the sum
  sum += new_sample;

  // Move to the next index, wrapping around if necessary
  index = (index + 1) % FILTER_SIZE;

  // Return the average
  return sum / FILTER_SIZE;
}


void setLabel(int newLabel) {
  label = newLabel;
  labelTimestamp = millis(); // Start the 2-second window

  // Update LEDs based on label
  digitalWrite(led1Pin, label == 1 ? HIGH : LOW);
  digitalWrite(led2Pin, label == 2 ? HIGH : LOW);
  digitalWrite(led3Pin, label == 3 ? HIGH : LOW);
}

void clearLabel() {
  label = 0; // Reset label to 0

  // Turn off all LEDs
  digitalWrite(led1Pin, LOW);
  digitalWrite(led2Pin, LOW);
  digitalWrite(led3Pin, LOW);
  Serial.print("ADC: ");
  Serial.print(0);
  Serial.print(" Label: ");
  Serial.println(0);
}
