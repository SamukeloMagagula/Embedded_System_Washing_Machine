#include <IRremote.hpp>

// IR Remote control codes for power level selection
#define REMOTE_CODE_ZERO  0xF30CBF00
#define REMOTE_CODE_ONE   0xEF10BF00
#define REMOTE_CODE_TWO   0xEE11BF00
#define REMOTE_CODE_THREE 0xED12BF00

// Hardware pin assignments
const int PIN_START_SWITCH = 10;
const int PIN_LEVEL_SENSOR = A0;
const int PIN_INLET_VALVE = 8;
const int PIN_DRAIN_PUMP = 9;
const int PIN_IR_RECEIVER = 3;

// Stepper motor control pins for drum rotation
int motorPins[] = {7, 6, 5, 4};

// System state variables
int currentPowerLevel = 0;

// Water level calibration (10% to 80% range)
const int THRESHOLD_FULL = 820;   // 80% capacity
const int THRESHOLD_EMPTY = 102;  // 10% minimum

// Required power for each operation
const int REQUIRED_POWER_FILLING = 1;
const int REQUIRED_POWER_AGITATION = 2;
const int REQUIRED_POWER_DRAINING = 1;
const int REQUIRED_POWER_SPINNING = 3;

void setup() {
  Serial.begin(9600);
  
  // Configure input pins
  pinMode(PIN_START_SWITCH, INPUT);
  
  // Configure output pins
  pinMode(PIN_DRAIN_PUMP, OUTPUT);
  pinMode(PIN_INLET_VALVE, OUTPUT);
  
  // Initialize stepper motor pins
  for (int i = 0; i < 4; i++) {
    pinMode(motorPins[i], OUTPUT);
    digitalWrite(motorPins[i], LOW);
  }
  
  // Ensure pumps and valves start in off state
  digitalWrite(PIN_DRAIN_PUMP, LOW);
  digitalWrite(PIN_INLET_VALVE, LOW);
  
  // Initialize IR receiver
  IrReceiver.begin(PIN_IR_RECEIVER, ENABLE_LED_FEEDBACK);

  Serial.println("==============================================");
  Serial.println(" SOLAR-POWERED WASHING MACHINE INITIALIZED");
  Serial.println("==============================================");
  Serial.println("-> Load laundry and add detergent");
  Serial.println("-> Press START to begin wash cycle");
  Serial.println("-> Use IR remote (0-3) to set available power\n");
}

void loop() {
  // Continuously monitor IR remote input
  processRemoteSignal();

  // Check if start button is pressed
  if (digitalRead(PIN_START_SWITCH) == HIGH) {
    Serial.println("\n********** WASH CYCLE INITIATED **********\n");
    delay(2000);
    
    // Execute complete washing sequence
    Serial.println("\n=== STAGE 1: INITIAL FILL ===\n");
    fillDrum();
    
    Serial.println("\n=== STAGE 2: WASHING ===\n");
    wash_rinse();
    
    Serial.println("\n=== STAGE 3: DRAIN DIRTY WATER ===\n");
    draining();
    
    Serial.println("\n=== STAGE 4: FILL FOR RINSE ===\n");
    fillDrum();
    
    Serial.println("\n=== STAGE 5: RINSING ===\n");
    wash_rinse();
    
    Serial.println("\n=== STAGE 6: FINAL DRAIN ===\n");
    draining();
    
    Serial.println("\n=== STAGE 7: SPINNING ===\n");
    spinning();
    
    Serial.println("\n********** CYCLE COMPLETE **********\n");
    Serial.println("Machine ready for next load\n");
    delay(5000);
  }
}

// Verify sufficient power is available before starting operation
void waitForSufficientPower(int powerNeeded) {
  Serial.print("[POWER CHECK] Operation requires level ");
  Serial.println(powerNeeded);
  
  while (currentPowerLevel < powerNeeded) {
    Serial.print(">>> Insufficient power. Need level ");
    Serial.print(powerNeeded);
    Serial.print(", currently at ");
    Serial.println(currentPowerLevel);
    processRemoteSignal();
    delay(500);
  }
  
  Serial.println(">>> Power sufficient - Proceeding\n");
}

// Process incoming IR remote signals
void processRemoteSignal() {
  if (IrReceiver.decode()) {
    unsigned long receivedCode = IrReceiver.decodedIRData.decodedRawData;
    
    switch (receivedCode) {
      case REMOTE_CODE_ZERO:
        currentPowerLevel = 0;
        Serial.println("[IR REMOTE] Power set to 0 (Standby)");
        break;
      case REMOTE_CODE_ONE:
        currentPowerLevel = 1;
        Serial.println("[IR REMOTE] Power set to 1 (Minimal)");
        break;
      case REMOTE_CODE_TWO:
        currentPowerLevel = 2;
        Serial.println("[IR REMOTE] Power set to 2 (Moderate)");
        break;
      case REMOTE_CODE_THREE:
        currentPowerLevel = 3;
        Serial.println("[IR REMOTE] Power set to 3 (Maximum)");
        break;
    }
    
    IrReceiver.resume();
  }
}

// Convert analog sensor reading to percentage
int getWaterPercentage() {
  int sensorValue = analogRead(PIN_LEVEL_SENSOR);
  int percentage = map(sensorValue, THRESHOLD_EMPTY, THRESHOLD_FULL, 10, 80);
  return constrain(percentage, 10, 80);
}

// Fill drum to specified capacity
void fillDrum() {
  waitForSufficientPower(REQUIRED_POWER_FILLING);
  
  Serial.println("[FILLING] Activating water inlet...");
  
  digitalWrite(PIN_INLET_VALVE, HIGH);
  
  while (analogRead(PIN_LEVEL_SENSOR) < THRESHOLD_FULL) {
    int currentLevel = getWaterPercentage();
    Serial.print(">>> Water at ");
    Serial.print(currentLevel);
    Serial.println("%");
    processRemoteSignal();
    delay(500);
  }
  
  digitalWrite(PIN_INLET_VALVE, LOW);
  Serial.println("[FILLING] Target capacity reached (80%)\n");
}

// Empty drum through drain pump
void draining() {
  waitForSufficientPower(REQUIRED_POWER_DRAINING);
  
  Serial.println("[DRAINING] Activating drain pump...");
  
  digitalWrite(PIN_DRAIN_PUMP, HIGH);
  digitalWrite(PIN_INLET_VALVE, LOW);
  
  while (analogRead(PIN_LEVEL_SENSOR) > THRESHOLD_EMPTY) {
    int currentLevel = getWaterPercentage();
    Serial.print(">>> Water at ");
    Serial.print(currentLevel);
    Serial.println("%");
    processRemoteSignal();
    delay(500);
  }
  
  digitalWrite(PIN_DRAIN_PUMP, LOW);
  Serial.println("[DRAINING] Minimum level reached (10%)\n");
}

// Perform wash or rinse agitation
void wash_rinse() {
  waitForSufficientPower(REQUIRED_POWER_AGITATION);
  
  Serial.println("[AGITATION] Beginning tumble sequence");

  // Execute three complete agitation patterns
  for (int cycle = 0; cycle < 3; cycle++) {
    Serial.print(">>> Pattern cycle ");
    Serial.println(cycle + 1);
    
    // Forward rotations
    for (int fwd = 0; fwd < 3; fwd++) {
      Serial.print("    Forward turn ");
      Serial.println(fwd + 1);
      rotateDrum(true, 300);
    }
    delay(500);
    
    // Reverse rotations
    for (int rev = 0; rev < 3; rev++) {
      Serial.print("    Reverse turn ");
      Serial.println(rev + 1);
      rotateDrum(false, 300);
    }
    delay(700);
  }
  
  // Deactivate all motor coils
  for (int i = 0; i < 4; i++) {
    digitalWrite(motorPins[i], LOW);
  }
  
  Serial.println("[AGITATION] Sequence complete\n");
}

// High-speed spin dry cycle
void spinning() {
  waitForSufficientPower(REQUIRED_POWER_SPINNING);
  
  Serial.println("\n=== STAGE: SPIN DRY ===\n");
  Serial.println("[SPINNING] High-speed rotation active...");
  
  digitalWrite(PIN_DRAIN_PUMP, HIGH);
  digitalWrite(PIN_INLET_VALVE, LOW);
  
  for (int rotation = 0; rotation < 10; rotation++) {
    Serial.print(">>> Revolution ");
    Serial.println(rotation + 1);
    rotateDrum(true, 100);
    processRemoteSignal();
  }
  
  digitalWrite(PIN_DRAIN_PUMP, LOW);
  Serial.println("[SPINNING] Laundry extraction complete\n");
}

// Control stepper motor rotation
void rotateDrum(bool directionForward, int delayTime) {
  const int coilPins[4] = {4, 5, 6, 7};
  
  // Half-step sequence for stepper motor
  int stepSequence[8][4] = {
    {0, 0, 1, 1},
    {0, 0, 1, 0},
    {0, 1, 1, 0},
    {0, 1, 0, 0},
    {1, 1, 0, 0},
    {1, 0, 0, 0},
    {1, 0, 0, 1},
    {0, 0, 0, 1}
  };

  if (directionForward) {
    // Execute forward sequence
    for (int step = 0; step < 8; step++) {
      for (int coil = 0; coil < 4; coil++) {
        digitalWrite(coilPins[coil], stepSequence[step][coil]);
      }
      delay(delayTime);
    }
  } else {
    // Execute reverse sequence
    for (int step = 7; step >= 0; step--) {
      for (int coil = 0; coil < 4; coil++) {
        digitalWrite(coilPins[coil], stepSequence[step][coil]);
      }
      delay(delayTime);
    }
  }

  delay(200);
}