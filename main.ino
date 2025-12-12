#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>  // Include the Servo library

// Define the LCD I2C address (0x27) and initialize it with 16 columns and 2 rows
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Define pin connections
const int fireSensorPin = A0;    // Fire sensor analog output
const int relayPin = 2;          // Relay module pin (Pin 2)
const int servoPin1 = 8;         // Servo 1 motor pin (Pin 8)
const int servoPin2 = 9;         // Servo 2 motor pin (Pin 9)
const int buzzerPin = 13;        // Buzzer pin (Pin 13)

// Create Servo objects
Servo waterPumpServo1;
Servo waterPumpServo2;

// Variables for servo sweeping
int servoAngle1 = 40;
int servoAngle2 = 40;
int servoDirection1 = 1;  // 1 for increasing angle, -1 for decreasing
int servoDirection2 = 1;  // 1 for increasing angle, -1 for decreasing
unsigned long lastServoMoveTime = 0;  // Time when servos last moved
const long servoMoveInterval = 15;    // Interval between servo movements (in ms)

// Variables for fire detection
bool fireDetected = false;            // Track if fire is detected
unsigned long fireDetectTime = 0;     // Time when fire was detected
unsigned long lastBuzzerTime = 0;     // Last time the buzzer made a sound
const long buzzerInterval = 300;      // Interval for buzzer sound (300 ms)

// Timing variables for printing live data every 1 second
unsigned long previousMillis = 0;  // Stores the last time the data was updated
const long interval = 1000;         // Interval to update the LCD (1 second)

// For LCD update optimization
static int lastFireLevel = -1;  // To store the last fire level printed

void setup() {
  // Start serial monitor
  Serial.begin(9600);

  // Initialize the LCD
  lcd.init();
  lcd.backlight();
  
  // Initialize the relay pin as an output
  pinMode(relayPin, OUTPUT);
  digitalWrite(relayPin, LOW);  // Initially turn off the relay (LOW turns the relay off)

  // Initialize the servo motors on pins 8 and 9
  waterPumpServo1.attach(servoPin1);
  waterPumpServo2.attach(servoPin2);
  
  // Initialize the buzzer pin as an output
  pinMode(buzzerPin, OUTPUT);
  
  // Display a welcome message on the LCD
  lcd.setCursor(0, 0);
  lcd.print("Fire Level: ");  // Static text on the first line
  delay(2000);  // Show for 2 seconds

  // Initial update of the second line
  lcd.setCursor(0, 1);
  lcd.print("              ");  // Clear second line before updating

  Wire.setClock(10000);
}

void loop() {
  // Read fire sensor value
  int fireLevel = analogRead(fireSensorPin);    // Fire sensor value

  // Check if 1 second has passed to update the display
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    // Save the last time you updated the display
    previousMillis = currentMillis;

    // Update only the second line with the new fire level if it's changed
    if (fireLevel != lastFireLevel) {
      lcd.setCursor(0, 1);  // Move cursor to the second line
      lcd.print("              ");  // Clear old value on the second line
      lcd.setCursor(0, 1);  // Move cursor to the second line again
      lcd.print(fireLevel);  // Print the new fire sensor value
      lastFireLevel = fireLevel;
    }
  }

  // Check if fire is detected (fireLevel < 600)
  if (fireLevel < 600) {  // Fire detected (sensor value less than 600)
    if (!fireDetected) {  // If it's the first time fire is detected
      fireDetected = true;
      fireDetectTime = millis();  // Record the time when fire was detected
      digitalWrite(relayPin, HIGH);  // Turn on the relay (fire detected, relay ON)
    }

    // Stop both servos immediately when fire is detected
    waterPumpServo1.write(waterPumpServo1.read());  // Keep Servo 1 at the current position
    waterPumpServo2.write(waterPumpServo2.read());  // Keep Servo 2 at the current position

    // Make the buzzer sound continuously
    soundFireSiren();
  } else {
    // When fire is not detected, reset conditions
    if (fireDetected) {
      digitalWrite(relayPin, LOW);  // No fire detected (turn off the relay)
    }
    
    fireDetected = false;  // Reset fire detection flag
    noTone(buzzerPin);  // Stop the buzzer sound

    // Servo sweeping between 40 and 140 degrees without blocking
    if (millis() - lastServoMoveTime >= servoMoveInterval) {
      lastServoMoveTime = millis();

      // Update Servo 1 (back and forth between 40° and 140°)
      if (servoAngle1 >= 140) {
        servoDirection1 = -1;  // Reverse direction when reaching 140°
      } else if (servoAngle1 <= 40) {
        servoDirection1 = 1;   // Reverse direction when reaching 40°
      }
      servoAngle1 += servoDirection1;  // Increment or decrement angle

      // Update Servo 2 (back and forth between 40° and 140°)
      if (servoAngle2 >= 140) {
        servoDirection2 = -1;  // Reverse direction when reaching 140°
      } else if (servoAngle2 <= 40) {
        servoDirection2 = 1;   // Reverse direction when reaching 40°
      }
      servoAngle2 += servoDirection2;  // Increment or decrement angle

      // Update servos with new angles
      waterPumpServo1.write(servoAngle1);
      waterPumpServo2.write(servoAngle2);
    }
  }

  // Optionally, print the fire level to the serial monitor for debugging
  Serial.print("Fire Level: ");
  Serial.println(fireLevel);
}

// Function to play a fire siren sound with a higher pitch
void soundFireSiren() {
  unsigned long currentTime = millis();
  if (currentTime - lastBuzzerTime >= buzzerInterval) {
    lastBuzzerTime = currentTime;  // Update the last time the buzzer sounded

    // Alternate between high and low pitch for the siren sound
    tone(buzzerPin, 2000);  // 2000 Hz tone (higher pitch)
    delay(300);              // Wait for 300ms
    noTone(buzzerPin);       // Turn off the tone
    delay(300);              // Wait for 300ms
    tone(buzzerPin, 5000);    // 500 Hz tone (low pitch)
    delay(300);              // Wait for 300ms
    noTone(buzzerPin);       // Turn off the tone
    delay(300);              // Wait for 300ms
  }
}
