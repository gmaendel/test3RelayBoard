/* 
 * Project myProject
 * Author: Your Name
 * Date: 
 * For comprehensive documentation and examples, please visit:
 * https://docs.particle.io/firmware/best-practices/firmware-template/
 */

// Include Particle Device OS APIs
#include "Particle.h"
#include "OLED_Display_128X64.h"

// Let Device OS manage the connection to the Particle Cloud
SYSTEM_MODE(AUTOMATIC);

// Run the application and system concurrently in separate threads
SYSTEM_THREAD(ENABLED);

// Show system, cloud connectivity, and application logs over USB
// View logs with CLI using 'particle serial monitor --follow'
SerialLogHandler logHandler(LOG_LEVEL_INFO);

namespace {

constexpr pin_t kRelayPins[] = {D2, D3, D4};
constexpr const char *const kRelayLabels[] = {
    "Relay 1 (D2)",
    "Relay 2 (D3)",
    "Relay 3 (D4)",
};
constexpr size_t kRelayCount = sizeof(kRelayPins) / sizeof(kRelayPins[0]);
constexpr unsigned long kRelayOnTimeMs = 5000;
constexpr unsigned long kRelayOffTimeMs = 5000;

static_assert(kRelayCount == (sizeof(kRelayLabels) / sizeof(kRelayLabels[0])),
              "Relay pin and label counts must match");

enum class CycleState { On, Off };

size_t currentRelayIndex = 0;
CycleState cycleState = CycleState::Off;
unsigned long lastStateChangeMs = 0;

void writeLine(uint8_t row, const char *text) {
    char buffer[17];
    size_t i = 0;
    if (text != nullptr) {
        for (; i < 16 && text[i] != '\0'; ++i) {
            buffer[i] = text[i];
        }
    }
    for (; i < 16; ++i) {
        buffer[i] = ' ';
    }
    buffer[16] = '\0';
    SeeedOled.setTextXY(row, 0);
    SeeedOled.putString(buffer);
}

void showRelayState(size_t index, const char *state) {
    writeLine(1, kRelayLabels[index]);
    writeLine(2, state);
}

void turnRelayOn(size_t index) {
    for (size_t i = 0; i < kRelayCount; ++i) {
        digitalWrite(kRelayPins[i], (i == index) ? HIGH : LOW);
    }
    showRelayState(index, "State: ON");
    Log.info("Relay %u ON (pin %u)", static_cast<unsigned int>(index + 1),
             static_cast<unsigned int>(kRelayPins[index]));
}

void turnRelayOff(size_t index) {
    digitalWrite(kRelayPins[index], LOW);
    showRelayState(index, "State: OFF");
    Log.info("Relay %u OFF (pin %u)", static_cast<unsigned int>(index + 1),
             static_cast<unsigned int>(kRelayPins[index]));
}

}  // namespace

// setup() runs once, when the device is first turned on
void setup() {
    for (size_t i = 0; i < kRelayCount; ++i) {
        pinMode(kRelayPins[i], OUTPUT);
        digitalWrite(kRelayPins[i], LOW);
    }

    Wire.begin();
    SeeedOled.clearDisplay();          //clear the screen and set start position to top left corner
    SeeedOled.setNormalDisplay();      //Set display to normal mode (i.e non-inverse mode)
    SeeedOled.setPageMode();           //Set addressing mode to Page Mode
    SeeedOled.setTextXY(0,0);          //Set the cursor to Xth Page, Yth Column  
    SeeedOled.putString("Hello World!"); //Print the String
    
    writeLine(0, "Relay Cycler");
    writeLine(1, "Initializing");
    writeLine(2, "Please wait...");
    writeLine(3, " ");

    currentRelayIndex = 0;
    turnRelayOn(currentRelayIndex);
    cycleState = CycleState::On;
    lastStateChangeMs = millis();
}

// loop() runs over and over again, as quickly as it can execute.
void loop() {
    const unsigned long now = millis();
    const unsigned long dwellTime =
        (cycleState == CycleState::On) ? kRelayOnTimeMs : kRelayOffTimeMs;

    if (now - lastStateChangeMs < dwellTime) {
        return;
    }

    lastStateChangeMs = now;

    if (cycleState == CycleState::On) {
        turnRelayOff(currentRelayIndex);
        cycleState = CycleState::Off;
    } else {
        currentRelayIndex = (currentRelayIndex + 1) % kRelayCount;
        turnRelayOn(currentRelayIndex);
        cycleState = CycleState::On;
    }
}
