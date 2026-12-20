# Smart Greenhouse (Arduino UNO)

A small automated greenhouse prototype built on an Arduino UNO. It keeps track of temperature, humidity, light and the current time, while also displaying everything on a 16x2 LCD. You can leave it running on its own or take over manually with an IR remote.

## How it works

There are two modes you can switch between using the remote:

- **AUTO:** When it gets dark (LDR drops below 400), the relay turns on the LED (standing in for a grow light). If the temperature hits 26.0°C, the stepper motor opens the vent ~90° and the buzzer beeps once. It won't close again until the temp drops below 25.0°C so the motor doesn't keep jittering around the threshold.
- **MAN:** You control the relay and the vent directly from the remote.

The LCD has two pages so the screen isn't cluttered:
- Page 0: Time (HH:MM:SS), temp, humidity, current mode, and relay state (`R:1` / `R:0`)
- Page 1: Current mode, raw LDR value, relay state (`ON` / `OFF`), and vent state (`OPEN` / `CLSD`)

Sensor updates run every second using `millis()` instead of `delay()`, so the IR remote stays responsive.

## Parts used

- Arduino UNO
- 16x2 LCD 
- DHT11 sensor
- LDR photoresistor
- DS1302 RTC module
- 28BYJ-48 stepper motor with ULN2003 driver
- 5V single-channel relay module
- LED + 220Ω resistor wired through the relay
- IR receiver + remote
- Passive buzzer

## Wiring

| Part | Module Pin | Arduino Pin |
| :--- | :--- | :--- |
| LCD 16x2 | RS, E, D4, D5, D6, D7 | 12, 11, 5, 4, 3, 2 |
| DHT11 | DATA | 7 |
| DS1302 RTC | DAT, CLK, RST | 9, 6, 10 |
| LDR | Out | A0 |
| Relay | IN / S | 8 |
| Stepper (ULN2003) | IN1, IN2, IN3, IN4 | A1, A2, A3, A4 |
| IR Receiver | OUT | A5 |
| Buzzer | + / - | 13 / GND |

For the relay load, `5V` goes to `COM`, and `NO` goes to the LED through the resistor (cathode to `GND`). Using an LED on a relay is obviously overkill on its own, it's just there to show the switching and keep the circuit ready for a real light or pump later.

## Circuit diagram

![Circuit Diagram](docs/wiring.png)

*Note: Tinkercad doesn't have the DHT11, DS1302, or 28BYJ-48 stepper, so the diagram uses a TMP36 for temperature, a Micro Servo for the vent, and skips the RTC hardware.*

## Photos

![Hardware Build](docs/build.jpg)
![IR Remote](docs/remote.jpg)


## IR remote codes

| Button | Hex | Action |
| :--- | :--- | :--- |
| Power / CH- | `0x45` | Switch AUTO / MAN |
| CH+ | `0x47` | Switch LCD page |
| 1 | `0x0C` | Relay ON/OFF (MAN mode) |
| 2 | `0x18` | Open/close vent (MAN mode) |

Different remotes send different codes, so if yours doesn't match, just open the Serial Monitor at 9600 baud and press the buttons to see what values print out.

## Libraries

All available in the Arduino IDE Library Manager (except the built-in ones):
- `LiquidCrystal` (built-in)
- `Stepper` (built-in)
- `DHT sensor library` by Adafruit
- `Rtc by Makuna`
- `IRremote` by Armin Joachimsmeyer

## A few bugs I ran into

- **`tone()` broke the IR remote:** After the buzzer beeped once, the remote stopped responding completely. Turns out both `tone()` and `IRremote` use Timer2 on the UNO. Replaced `tone()` with a quick manual square wave (`beepBuzzer()`) using `delayMicroseconds()`.
- **Random clicking from the buzzer:** The buzzer was ticking quietly on its own because `IRremote` blinks the onboard LED on pin 13 by default—the same pin I had the buzzer on. Passing `DISABLE_LED_FEEDBACK` to `IrReceiver.begin()` stopped it.
- **Stepper wouldn't turn properly:** Had to swap the middle two pins (`A1, A3, A2, A4`) when initializing the `Stepper` library so the coils fire in the right order for the 28BYJ-48.
