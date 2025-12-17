#include <IRremote.hpp>
#include <LiquidCrystal.h>

// -------------------- Arduino RPS Bot with Scoreboard (No Ties) --------------------
const int IR_RECEIVE_PIN = 6;
const int HISTORY_SIZE = 20;
String history[HISTORY_SIZE];
int historyCount = 0;
 LiquidCrystal lcd(10, 11, 5, 4, 3, 2);

// Transition matrix: matrix[lastMove][nextMove]
int transitionMatrix[3][3] = {0};

// Difficulty: 0.0 = easy, 1.0 = hard
const float BOT_DIFFICULTY = 0.7;

// Button pins
const int BUTTON_ROCK = 13;
const int BUTTON_PAPER = 7;
const int BUTTON_SCISSORS = 8;

// Debounce variables
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Previous button states
int lastButtonStateRock = 0;
int lastButtonStatePaper = 0;
int lastButtonStateScissors = 0;

// Scoreboard
int playerScore = 0;
int botScore = 0;

void setup() {
  Serial.begin(9600);
  randomSeed(analogRead(A0));

  pinMode(BUTTON_ROCK, INPUT);
  pinMode(BUTTON_PAPER, INPUT);
  pinMode(BUTTON_SCISSORS, INPUT);

  Serial.println("Rock-Paper-Scissors Bot with Scoreboard");
  Serial.println("Press buttons: Rock=D6, Paper=D7, Scissors=D8");
  // Serial.println("Bot learns your patterns and sometimes lets you win!");
   lcd.begin(16, 2);
  printScores();
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK); // Start the receiver
  // pinMode(D3, INPUT);
  // pinMode(ledPin, OUTPUT);
  // Serial.begin(9600);
}

void loop() {
  int readingRock = 0;
  int readingPaper = 0;
  int readingScissors = 0;
  if (IrReceiver.decode()) 
  {
    Serial.println(IrReceiver.decodedIRData.decodedRawData, HEX);
    IrReceiver.printIRResultShort(&Serial);

    switch(IrReceiver.decodedIRData.decodedRawData)
    {
      case 0xB4: //Keypad button "5"
        readingRock = 1;
        break;
      case 0xF5: //Keypad button "5"
        readingPaper = 1;
        break;
      case 0xB3: //Keypad button "5"
        readingScissors = 1;
        break;
      default:
        readingRock = 0;
        readingPaper = 0;
        readingScissors = 0;
        break;
    }

    IrReceiver.resume(); // Enable receiving of the next value
  }
  // Read buttons
  

  // Debounce and detect button press (LOW -> HIGH)
  if ((millis() - lastDebounceTime) > debounceDelay) {
    int playerIndex = -1;

    if (readingRock == 1 && lastButtonStateRock == 0) playerIndex = 0;
    else if (readingPaper == 1 && lastButtonStatePaper == 0) playerIndex = 1;
    else if (readingScissors == 1 && lastButtonStateScissors == 0) playerIndex = 2;

    if (playerIndex != -1) {
      lastDebounceTime = millis();
      playTurn(playerIndex);
    }
  }

  // Update previous states
  lastButtonStateRock = readingRock;
  lastButtonStatePaper = readingPaper;
  lastButtonStateScissors = readingScissors;
  

}
// -------------------- Bot prediction function --------------------
int predictBotMove(float difficulty = 0.7) {
  if (historyCount < 2) return random(0, 3);

  int lastIndex = history[historyCount - 1].toInt() - 1;
  int maxCount = -1;
  int predictedIndex = 0;

  for (int i = 0; i < 3; i++) {
    if (transitionMatrix[lastIndex][i] > maxCount) {
      maxCount = transitionMatrix[lastIndex][i];
      predictedIndex = i;
    }
  }

  if (maxCount == 0) return random(0, 3);

  // Decide whether to play smart or randomly
  float r = random(0, 100) / 100.0;
  if (r < difficulty) return (predictedIndex + 1) % 3; // smart move
  else return random(0, 3); // random move
}

// -------------------- Play one turn --------------------
void playTurn(int playerIndex) {
  // Update transition matrix
  if (historyCount > 0) {
    int lastIndex = history[historyCount - 1].toInt() - 1;
    transitionMatrix[lastIndex][playerIndex]++;
  }

  // Predict bot move
  int botIndex = predictBotMove(BOT_DIFFICULTY);

  // Save player move to history
  if (historyCount < HISTORY_SIZE) history[historyCount++] = String(playerIndex + 1);
  else {
    // Shift history if full
    for (int i = 1; i < HISTORY_SIZE; i++) history[i - 1] = history[i];
    history[HISTORY_SIZE - 1] = String(playerIndex + 1);
  }

  // Show moves
  Serial.print("You chose: "); Serial.println(moveName(playerIndex));
  Serial.print("Bot chose: "); Serial.println(moveName(botIndex));
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("AI");
  lcd.setCursor(0, 1);
  lcd.print(moveName(botIndex));
  lcd.setCursor(13, 0);
  lcd.print("YOU");
  lcd.setCursor((16 - moveName(playerIndex).length()), 1);
  lcd.print(moveName(playerIndex));
  delay(2000);
  lcd.clear();
  // Determine result and update scores (ignore tie)
  if (playerIndex == botIndex) {
    // Serial.println("It's a tie! No points awarded.");
    lcd.setCursor(6, 0);
    lcd.print("TIE!");
  } else if ((playerIndex + 1) % 3 == botIndex) {
    // Serial.println("Bot wins!");
    lcd.setCursor(4, 0);
    lcd.print("AI wins!");
    botScore++;
  } else {
    // Serial.println("You win!");
    lcd.setCursor(5, 0);
    lcd.print("You win!");
    playerScore++;
  }
  delay(2000);
  printScores();
}


// -------------------- Helper: move name --------------------
String moveName(int index) {
  if (index == 0) return "Rock";
  if (index == 1) return "Paper";
  return "Scissors";
}

// -------------------- Print scoreboard --------------------
void printScores() {
  lcd.clear();
  Serial.print("Score -> You: "); Serial.print(playerScore);
  Serial.print(" | Bot: "); Serial.println(botScore);
  Serial.println("===================");
  lcd.setCursor(0, 0);
  lcd.print("AI");
  lcd.setCursor(0, 1);
  lcd.print(botScore);
  lcd.setCursor(13, 0);
  lcd.print("YOU");
  lcd.setCursor(13, 1);
  lcd.print(playerScore);
}
