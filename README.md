# Embedded Password-Based Door Lock System

Hardware project completed October 2026 in about 5 days.

## Prototype

![Prototype](prototype.jpg)

## How it works

- A 4x4 matrix keypad takes a 4-digit password. Press `#` to submit, `*` to clear.
- Correct password: relay unlocks for 4 seconds, green LED on, short beep.
- Wrong password: red LED and buzzer. After 3 wrong attempts, 10 second lockout with blinking red LED.

## Components in code

- Keypad: rows 9, 8, 7, 6; columns 5, 4, 3, 2
- Relay: pin 10
- Green LED: pin 11
- Red LED: pin 12
- Buzzer: pin 13
