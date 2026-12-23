#include <Arduino.h>
#include <string.h>

#define PASSWORD_LEN 4
#define MAX_ATTEMPTS 3
#define LOCK_OPEN_MS 4000UL
#define LOCKOUT_MS   10000UL

const char STORED_PASSWORD[PASSWORD_LEN + 1] = "1234";

const uint8_t ROW_PINS[4] = {9, 8, 7, 6};
const uint8_t COL_PINS[4] = {5, 4, 3, 2};
const char KEYMAP[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

const uint8_t PIN_RELAY = 10;
const uint8_t PIN_LED_OK = 11;
const uint8_t PIN_LED_ERR = 12;
const uint8_t PIN_BUZZER = 13;

char inputBuf[PASSWORD_LEN + 1];
uint8_t inputIdx = 0;
uint8_t failedAttempts = 0;

bool doorUnlocked = false;
unsigned long unlockUntilMs = 0;

bool isLockedOut = false;
unsigned long lockoutUntilMs = 0;

char scanKeypad(void) {
    static char lastKey = '\0';
    static unsigned long lastDebounceMs = 0;
    char detected = '\0';

    for (uint8_t r = 0; r < 4; r++) {
        digitalWrite(ROW_PINS[r], LOW);
        for (uint8_t c = 0; c < 4; c++) {
            if (digitalRead(COL_PINS[c]) == LOW) {
                detected = KEYMAP[r][c];
                break;
            }
        }
        digitalWrite(ROW_PINS[r], HIGH);
        if (detected != '\0') break;
    }

    unsigned long now = millis();
    if (detected != lastKey && (now - lastDebounceMs) > 50) {
        lastDebounceMs = now;
        lastKey = detected;
        if (detected != '\0') {
            return detected;
        }
    }
    return '\0';
}

void beep(uint16_t durationMs) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(durationMs);
    digitalWrite(PIN_BUZZER, LOW);
}

void resetInput(void) {
    memset(inputBuf, 0, sizeof(inputBuf));
    inputIdx = 0;
}

void unlockDoor(void) {
    doorUnlocked = true;
    unlockUntilMs = millis() + LOCK_OPEN_MS;
    failedAttempts = 0;
    resetInput();

    digitalWrite(PIN_RELAY, HIGH);
    digitalWrite(PIN_LED_OK, HIGH);
    digitalWrite(PIN_LED_ERR, LOW);
    beep(150);
}

void lockDoor(void) {
    doorUnlocked = false;
    digitalWrite(PIN_RELAY, LOW);
    digitalWrite(PIN_LED_OK, LOW);
}

void setup(void) {
    for (uint8_t r = 0; r < 4; r++) {
        pinMode(ROW_PINS[r], OUTPUT);
        digitalWrite(ROW_PINS[r], HIGH);
    }
    for (uint8_t c = 0; c < 4; c++) {
        pinMode(COL_PINS[c], INPUT_PULLUP);
    }

    pinMode(PIN_RELAY, OUTPUT);
    pinMode(PIN_LED_OK, OUTPUT);
    pinMode(PIN_LED_ERR, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);

    digitalWrite(PIN_RELAY, LOW);
    digitalWrite(PIN_LED_OK, LOW);
    digitalWrite(PIN_LED_ERR, LOW);
    digitalWrite(PIN_BUZZER, LOW);
}

void loop(void) {
    unsigned long now = millis();

    if (doorUnlocked && (long)(now - unlockUntilMs) >= 0) {
        lockDoor();
    }

    if (isLockedOut) {
        digitalWrite(PIN_LED_ERR, ((now / 250) % 2) == 0);
        if ((long)(now - lockoutUntilMs) >= 0) {
            isLockedOut = false;
            failedAttempts = 0;
            digitalWrite(PIN_LED_ERR, LOW);
        }
        return;
    }

    char key = scanKeypad();
    if (key == '\0') return;

    if (key == '*') {
        resetInput();
        beep(60);
        return;
    }

    if (key == '#') {
        inputBuf[inputIdx] = '\0';
        if (strcmp(inputBuf, STORED_PASSWORD) == 0) {
            unlockDoor();
        } else {
            failedAttempts++;
            resetInput();
            digitalWrite(PIN_LED_ERR, HIGH);
            beep(400);
            delay(250);
            digitalWrite(PIN_LED_ERR, LOW);

            if (failedAttempts >= MAX_ATTEMPTS) {
                isLockedOut = true;
                lockoutUntilMs = millis() + LOCKOUT_MS;
            }
        }
        return;
    }

    if (inputIdx < PASSWORD_LEN) {
        inputBuf[inputIdx++] = key;
        beep(40);
    }
}
