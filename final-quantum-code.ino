#include <LiquidCrystal.h> 

LiquidCrystal lcd(2,4,7,8,10,11);

struct Qubit {
  bool value;           // 0 or 1 (classical-like)
  bool isSuperposed;    // true if in H "mode"
  bool phase1;          // phase marker for |1>
};

// Pin definitions
const int LEDA0 = 3;   // Qubit A, "0" LED
const int LEDA1 = 5;   // Qubit A, "1" LED
const int LEDB0 = 6;   // Qubit B, "0" LED
const int LEDB1 = 9;   // Qubit B, "1" LED
const int LEDAPHASE = A1;
const int LEDBPHASE = A2;
int leftButton = 12;
int rightButton = 13;
int counter=0;

// Gate selection
int gateIndex = 0;
int prevGateIndex = -1;

// Qubits
Qubit A = {0,false,true};
Qubit B = {0,false,true};

// Gate names for LCD and Serial
const char* gateNames[] = {"H_A","H_B","X_A","X_B","Z_A","Z_B","CNOT","MEASURE"};

// Function prototypes
void gateH(Qubit &q);
void gateX(Qubit &q);
void gateZ(Qubit &q);
void gateCNOT(Qubit &ctrl, Qubit &tgt);
void measure(Qubit &q);
void showQubits();
int randBit();
void applyGate(int gate);
void updateLCD(const char* gateName);
void showApplied(const char* gateName);

void setup() {
  	pinMode(LEDA0, OUTPUT);
  	pinMode(LEDA1, OUTPUT);
  	pinMode(LEDB0, OUTPUT);
  	pinMode(LEDB1, OUTPUT);
  	pinMode(LEDAPHASE, OUTPUT);
  	pinMode(LEDBPHASE, OUTPUT);
  	pinMode(leftButton, INPUT);
  	pinMode(rightButton, INPUT);
  
  	Serial.begin(9600);
  	randomSeed(analogRead(A0));

  	Serial.println("Quantum Gate Simulator");
  	Serial.println("Press LEFT button to change gate, RIGHT button to apply gate.");
  	Serial.println("H_A / H_B -> Hadamard on qubit A or B");
  	Serial.println("X_A / X_B -> Pauli-X on qubit A or B");
  	Serial.println("Z_A / Z_B -> Pauli-Z on qubit A or B");
  	Serial.println("CNOT -> CNOT A->B");
  	Serial.println("MEASURE -> Measure both qubits");
  	Serial.println();

	lcd.begin(16, 2);
	lcd.setCursor(0,0);          // first row, first column
	lcd.print("Quantum Gate");    // first 16 characters
	lcd.setCursor(0,1);          // second row, first column
	lcd.print("Simulator");  
  	delay(2000);
  	lcd.clear();

  	showQubits(); 
  	updateLCD(gateNames[gateIndex]);
}

void loop() {
  // Gate select button
  if (digitalRead(leftButton) == HIGH) {
    delay(150);
    gateIndex++;
    if (gateIndex > 7) gateIndex = 0;
  }

  // Show current gate
  if (gateIndex != prevGateIndex) {
    //Serial.print("Current Gate: ");		//Shows the current gate. need both lines
    //Serial.println(gateNames[gateIndex]);
    prevGateIndex = gateIndex;
    updateLCD(gateNames[gateIndex]);
  }

  // Apply gate button
  if (digitalRead(rightButton) == HIGH) {
    delay(150);
    applyGate(gateIndex);
  }
}

// ----------------- Gates -----------------
void gateH(Qubit &q){ q.isSuperposed = true; }
void gateX(Qubit &q){ q.value = !q.value; q.isSuperposed=false; }
void gateZ(Qubit &q){ q.phase1 = !q.phase1; }

void gateCNOT(Qubit &ctrl, Qubit &tgt){
  if (!ctrl.isSuperposed && ctrl.value==1){ gateX(tgt); }
}

// ----------------- Measurement -----------------
void measure(Qubit &q){
  if (q.isSuperposed){
    q.value = randBit();  // Collapse to 0 or 1
    q.isSuperposed = false;
  }

  // Optional phase flash
  if (q.value == 1 && q.phase1){
    int led = (&q==&A)?LEDA1:LEDB1;
    for(int i=0;i<3;i++){
      analogWrite(led,255);
      delay(100);
      analogWrite(led,0);
      delay(100);
    }
  }
  showQubits(); // Immediately update LEDs after measurement
}

// ----------------- Apply Gate -----------------
void applyGate(int gate){
  switch(gate){
    case 0: gateH(A); showApplied("H_A"); break;
    case 1: gateH(B); showApplied("H_B"); break;
    case 2: gateX(A); showApplied("X_A"); break;
    case 3: gateX(B); showApplied("X_B"); break;
    case 4: gateZ(A); showApplied("Z_A"); break;
    case 5: gateZ(B); showApplied("Z_B"); break;
    case 6: gateCNOT(A,B); showApplied("CNOT"); Serial.println("CNOT A->B applied"); break;
    case 7: 
    	measure(A); 
    	measure(B); 
    	showApplied("MEAS"); 
      	// CSV output only on measurement
    	counter++;
        //Serial.print(counter);	//These 2 lines add a column of numbers on the table, 
      	//Serial.print(",");
      	Serial.print(A.value);
      	Serial.print(",");
      	Serial.println(B.value);
      	break;
  }
  showQubits();
  updateLCD(gateNames[gate]);
}

// ----------------- Show Qubits -----------------
void showQubits(){
  // Qubit A
  if (A.isSuperposed){
    analogWrite(LEDA0, 35); analogWrite(LEDA1, 35); // dim LEDs
  } else {
    if (A.value == 0){ analogWrite(LEDA0,0); analogWrite(LEDA1,255); }
    else { analogWrite(LEDA0,255); analogWrite(LEDA1,0); }
  }
  digitalWrite(LEDAPHASE, A.phase1 ? LOW : HIGH);

  // Qubit B
  if (B.isSuperposed){
    analogWrite(LEDB0, 35); analogWrite(LEDB1, 35);
  } else {
    if (B.value == 0){ analogWrite(LEDB0,0); analogWrite(LEDB1,255); }
    else { analogWrite(LEDB0,255); analogWrite(LEDB1,0); }
  }
  digitalWrite(LEDBPHASE, B.phase1 ? LOW : HIGH);
}

// ----------------- Random bit -----------------
int randBit(){
  int r=0;
  for(int i=0;i<8;i++){ r ^= (analogRead(A0) & 1); delay(2); }
  return r & 1;
}

// ----------------- LCD Functions -----------------
void updateLCD(const char* gateName){
  lcd.clear();
  lcd.setCursor(0,0);

  String line = String(gateName);
  while(line.length() < 8) line += " ";  // pad gate name
  line += "A" + String(A.value) + " B" + String(B.value);
  lcd.print(line);

  lcd.setCursor(0,1);
  lcd.print("Applied:Ready");
}

void showApplied(const char* gateName){
  lcd.setCursor(0,1);
  lcd.print("Applied:");
  lcd.print(gateName);
  lcd.print("     "); // clear leftover chars
  delay(1000);        // stay for 1 second

  lcd.setCursor(0,1);
  lcd.print("Applied:Ready   ");
}
