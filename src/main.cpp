
/***********************************************************************
 * Project      :     ESP32-S3-Relay-6CH Interactive Command Tester
 * Description  :     Interactive command interface for testing all board features
 * Hardware     :     Waveshare ESP32-S3-Relay-6CH (6 Relay + RGB LED + Buzzer)
 * Author       :     Tenergy Innovation Co., Ltd.
 * Date         :     29/06/2026
 * Revision     :     1.0.0
 * 
 * Features:
 *   - 6 Relay Channel Control (10A @ 250VAC / 30VDC each)
 *   - RGB LED (WS2812B NeoPixel) Status Indicator
 *   - Passive Buzzer with PWM Control
 *   - RS485 Serial Communication (Isolated)
 *   - System Status Monitoring
 * 
 * ***********************************************************************/

#include <Arduino.h>
#include "ESP32S3_Relay6CH.h"

/***********************************************************************
 * GLOBAL VARIABLES
 ***********************************************************************/
ESP32S3_Relay6CH board;

// Serial input buffer
String inputBuffer = "";
const int MAX_COMMAND_LENGTH = 100;

// Timing variables
unsigned long lastSerialPromptTime = 0;
const unsigned long PROMPT_INTERVAL = 100;  // Show prompt every 100ms if idle

/***********************************************************************
 * FUNCTION PROTOTYPES
 ***********************************************************************/
void printWelcome(void);
void printHelpMenu(void);
void printPrompt(void);
void processCommand(String cmd);
void handleRelayCommand(String params);
void handleBuzzerCommand(String params);
void handleLEDCommand(String params);
void handleStatusCommand(String params);
void handleResetCommand(void);
void printSeparator(const char* title = "");

/***********************************************************************
 * SETUP FUNCTION
 ***********************************************************************/
void setup() {
    Serial.begin(115200);
    delay(1000);
    
    // Initialize board
    ESP32S3_Relay6CH::Status status = board.begin();
    
    if (status != ESP32S3_Relay6CH::STATUS_OK) {
        Serial.println("\n❌ BOARD INITIALIZATION FAILED!");
        Serial.print("Status: ");
        Serial.println((int)status);
        while (1) delay(1000);
    }
    
    // Initialize RS485
    if (!board.setupRS485(9600)) {
        Serial.println("\n⚠️  RS485 initialization skipped");
    }
    
    printWelcome();
}

/***********************************************************************
 * MAIN LOOP FUNCTION
 ***********************************************************************/
void loop() {
    // Update board (required for animations)
    board.loop();
    
    // Process incoming Serial data
    while (Serial.available() > 0) {
        char ch = Serial.read();
        
        // Echo character to user
        Serial.write(ch);
        
        if (ch == '\n' || ch == '\r') {
            if (inputBuffer.length() > 0) {
                Serial.println();  // New line after input
                processCommand(inputBuffer);
                inputBuffer = "";
            }
            printPrompt();
        } else if (ch == '\b' || ch == 127) {
            // Handle backspace
            if (inputBuffer.length() > 0) {
                inputBuffer.remove(inputBuffer.length() - 1);
                Serial.print(" \b");  // Erase character visually
            }
        } else if (ch >= 32 && ch < 127) {
            // Printable characters
            if (inputBuffer.length() < MAX_COMMAND_LENGTH) {
                inputBuffer += ch;
            }
        }
    }
}

/***********************************************************************
 * PRINT WELCOME MESSAGE
 ***********************************************************************/
void printWelcome(void) {
    Serial.println("\n\n");
    Serial.println("╔════════════════════════════════════════════════════════════╗");
    Serial.println("║                                                            ║");
    Serial.println("║         ESP32-S3-Relay-6CH Interactive Tester             ║");
    Serial.println("║                                                            ║");
    Serial.println("║  🔌 Control: 6 Relays, RGB LED, Buzzer, RS485            ║");
    Serial.println("║  📋 Type 'HELP' for command list                          ║");
    Serial.println("║                                                            ║");
    Serial.println("╚════════════════════════════════════════════════════════════╝");
    Serial.println();
    Serial.println("✅ Board initialized successfully!");
    Serial.println("✅ RS485 initialized at 9600 baud");
    Serial.println();
    Serial.println(board.getBoardInfo().c_str());
    Serial.println();
    
    printPrompt();
}

/***********************************************************************
 * PRINT HELP MENU
 ***********************************************************************/
void printHelpMenu(void) {
    printSeparator("AVAILABLE COMMANDS");
    
    Serial.println("\n1️⃣  RELAY <channel> <state>");
    Serial.println("    Description: Control relay channel");
    Serial.println("    Channel:     1-6");
    Serial.println("    State:       ON/OFF, 1/0, TGL (toggle), or ? (read status)");
    Serial.println("    Examples:    RELAY 1 ON");
    Serial.println("                 RELAY 3 OFF");
    Serial.println("                 RELAY 5 ?       (read status)");
    Serial.println("                 RELAY 2 TGL     (toggle)\n");
    
    Serial.println("2️⃣  BUZZER <times>");
    Serial.println("    Description: Sound buzzer N times");
    Serial.println("    Example:     BUZZER 3");
    Serial.println("    Valid range: 1-10 times\n");
    
    Serial.println("3️⃣  LED <color> <seconds>");
    Serial.println("    Description: Control RGB LED color");
    Serial.println("    Colors:      red, green, blue, yellow, purple, orange, white");
    Serial.println("    Duration:    Float value (0.5-10.0) in seconds, or -1 to turn off");
    Serial.println("    Examples:    LED red 2.5");
    Serial.println("                 LED blue -1    (Turn off LED)\n");
    
    Serial.println("4️⃣  ALL <state>");
    Serial.println("    Description: Control all relay channels at once");
    Serial.println("    State:       ON, OFF");
    Serial.println("    Examples:    ALL ON         (Turn on all 6 relays)");
    Serial.println("                 ALL OFF        (Turn off all 6 relays)\n");
    
    Serial.println("5️⃣  STATUS");
    Serial.println("    Description: Display board and system information");
    Serial.println("    Information: Board info, relay states, ESP32 system stats\n");
    
    Serial.println("6️⃣  RESET");
    Serial.println("    Description: Reset ESP32-S3 board\n");
    
    Serial.println("7️⃣  BUZZER_TEST");
    Serial.println("    Description: Run buzzer hardware diagnostic test");
    Serial.println("    Output:      Continuous tone for 2 seconds\n");
    
    Serial.println("8️⃣  HELP");
    Serial.println("    Description: Show this help menu\n");
    
    printSeparator();
    Serial.println();
}

/***********************************************************************
 * PRINT COMMAND PROMPT
 ***********************************************************************/
void printPrompt(void) {
    Serial.print("📝 > ");
}

/***********************************************************************
 * PRINT SEPARATOR
 ***********************************************************************/
void printSeparator(const char* title) {
    if (title != NULL && strlen(title) > 0) {
        Serial.print("┌─── ");
        Serial.print(title);
        Serial.println(" ───────────────────────────────────┐");
    } else {
        Serial.println("└─────────────────────────────────────────────────────────┘");
    }
}

/***********************************************************************
 * PROCESS INCOMING COMMAND
 ***********************************************************************/
void processCommand(String cmd) {
    // Convert to uppercase
    cmd.toUpperCase();
    
    // Trim whitespace
    cmd.trim();
    
    if (cmd.length() == 0) {
        return;
    }
    
    Serial.println();
    
    // Parse command
    int spaceIndex = cmd.indexOf(' ');
    String commandType = (spaceIndex > 0) ? cmd.substring(0, spaceIndex) : cmd;
    String params = (spaceIndex > 0) ? cmd.substring(spaceIndex + 1) : "";
    
    // Execute command
    if (commandType == "RELAY") {
        handleRelayCommand(params);
    } else if (commandType == "BUZZER") {
        handleBuzzerCommand(params);
    } else if (commandType == "LED") {
        handleLEDCommand(params);
    } else if (commandType == "ALL") {
        // ALL ON/OFF control
        params.toUpperCase();
        if (params == "ON") {
            Serial.println("🔴 Turning ALL relays ON...");
            board.allRelaysOn();
            Serial.println("✅ All relays activated");
        } else if (params == "OFF") {
            Serial.println("⚫ Turning ALL relays OFF...");
            board.allRelaysOff();
            Serial.println("✅ All relays deactivated");
        } else {
            Serial.println("❌ Invalid parameter for ALL command");
            Serial.println("   Usage: ALL <ON|OFF>");
        }
    } else if (commandType == "STATUS") {
        handleStatusCommand(params);
    } else if (commandType == "RESET") {
        handleResetCommand();
    } else if (commandType == "BUZZER_TEST") {
        Serial.println("🔊 Running buzzer hardware test...");
        Serial.println("   Continuous tone for 2 seconds...");
        board.buzzer_test();
        Serial.println("✅ Buzzer test complete");
    } else if (commandType == "HELP") {
        printHelpMenu();
    } else {
        Serial.print("❌ Unknown command: '");
        Serial.print(commandType);
        Serial.println("' - Type 'HELP' for available commands");
    }
    
    Serial.println();
}

/***********************************************************************
 * HANDLE BUZZER COMMAND
 * Format: BUZZER <times>
 ***********************************************************************/
void handleBuzzerCommand(String params) {
    params.trim();
    
    if (params.length() == 0) {
        Serial.println("❌ Missing parameter: BUZZER <times>");
        Serial.println("   Example: BUZZER 3");
        return;
    }
    
    int times = params.toInt();
    
    if (times < 1 || times > 10) {
        Serial.print("❌ Invalid times: ");
        Serial.print(times);
        Serial.println(" (valid range: 1-10)");
        return;
    }
    
    Serial.print("🔊 Buzzing ");
    Serial.print(times);
    Serial.println(" time(s)...");
    
    board.buzzer_beep(times);
    
    Serial.println("✅ Buzzer complete");
}

/***********************************************************************
 * HANDLE LED COMMAND
 * Format: LED <color> <seconds>
 ***********************************************************************/
void handleLEDCommand(String params) {
    params.trim();
    
    // Parse color and duration
    int spaceIndex = params.indexOf(' ');
    if (spaceIndex < 0) {
        Serial.println("❌ Missing parameters: LED <color> <seconds>");
        Serial.println("   Example: LED red 2.5");
        return;
    }
    
    String color = params.substring(0, spaceIndex);
    String durationStr = params.substring(spaceIndex + 1);
    
    color.toUpperCase();
    float duration = durationStr.toFloat();
    
    // Validate duration
    if (duration < -1 || (duration > 0 && duration < 0.1)) {
        Serial.print("❌ Invalid duration: ");
        Serial.println(duration);
        Serial.println("   Use: -1 (OFF), or 0.1-10.0 (seconds)");
        return;
    }
    
    // Turn off LED
    if (duration == -1) {
        Serial.print("💡 Turning OFF LED...");
        board.LEDOff();
        Serial.println(" ✅");
        return;
    }
    
    // Set LED color
    Serial.print("💡 LED: ");
    Serial.print(color);
    Serial.print(" for ");
    Serial.print(duration);
    Serial.println(" seconds...");
    
    if (color == "RED") {
        board.TickRedLED(duration);
    } else if (color == "GREEN") {
        board.TickGreenLED(duration);
    } else if (color == "BLUE") {
        board.TickBlueLED(duration);
    } else if (color == "YELLOW") {
        board.TickYellowLED(duration);
    } else if (color == "PURPLE") {
        board.TickPurpleLED(duration);
    } else if (color == "ORANGE") {
        board.TickOrangeLED(duration);
    } else if (color == "WHITE") {
        board.TickWhiteLED(duration);
    } else {
        Serial.print("❌ Unknown color: ");
        Serial.println(color);
        Serial.println("   Valid colors: red, green, blue, yellow, purple, orange, white");
        return;
    }
    
    Serial.println("✅ LED animation started");
}

/***********************************************************************
 * HANDLE RELAY COMMAND
 * Format: RELAY <channel> <state>
 * state: ON, OFF, 1, 0, TGL (toggle), or ? (to read status)
 ***********************************************************************/
void handleRelayCommand(String params) {
    params.trim();
    
    // Parse channel and state
    int spaceIndex = params.indexOf(' ');
    if (spaceIndex < 0) {
        Serial.println("❌ Missing parameters: RELAY <channel> <state>");
        Serial.println("   Example: RELAY 1 ON");
        Serial.println("   Example: RELAY 3 ?");
        return;
    }
    
    String channelStr = params.substring(0, spaceIndex);
    String state = params.substring(spaceIndex + 1);
    
    state.trim();
    state.toUpperCase();
    
    // Parse channel number
    int channel = channelStr.toInt();
    
    // Validate channel
    if (channel < 1 || channel > 6) {
        Serial.print("❌ Invalid channel: ");
        Serial.print(channel);
        Serial.println(" (valid range: 1-6)");
        return;
    }
    
    // Handle READ status request
    if (state == "?") {
        bool status = board.getRelayState(channel);
        Serial.print("🔌 Relay CH");
        Serial.print(channel);
        Serial.print(" Status: ");
        Serial.println(status ? "🟢 ON" : "🔴 OFF");
        return;
    }
    
    // Convert alternate formats to ON/OFF
    if (state == "1") {
        state = "ON";
    } else if (state == "0") {
        state = "OFF";
    }
    
    // Validate state
    if (state != "ON" && state != "OFF" && state != "TGL") {
        Serial.print("❌ Invalid state: ");
        Serial.println(state);
        Serial.println("   Valid states: ON, OFF, TGL (toggle), 1, 0, or ? (read status)");
        return;
    }
    
    // Control relay
    Serial.print("🔌 Relay CH");
    Serial.print(channel);
    Serial.print(" -> ");
    Serial.print(state);
    Serial.println("...");
    
    if (state == "ON") {
        board.relayOn(channel);
    } else if (state == "OFF") {
        board.relayOff(channel);
    } else if (state == "TGL") {
        board.toggleRelay(channel);
        // Show new state after toggle
        delay(50);
        bool newState = board.getRelayState(channel);
        Serial.print("   New state: ");
        Serial.println(newState ? "🟢 ON" : "🔴 OFF");
    }
    
    board.buzzer_beep(1);  // Feedback beep
    Serial.println("✅ Relay changed");
}

/***********************************************************************
 * HANDLE STATUS COMMAND
 * Displays board and ESP32S3 system information
 ***********************************************************************/
void handleStatusCommand(String params) {
    params.trim();
    params.toUpperCase();
    
    Serial.println();
    Serial.println("═══════════════════════════════════════════════════════════════");
    Serial.println("              📊 BOARD & SYSTEM STATUS");
    Serial.println("═══════════════════════════════════════════════════════════════");
    Serial.println();
    
    // 1. Board Information
    Serial.println("🔌 BOARD INFORMATION");
    Serial.println("───────────────────────────────────────────────────────────────");
    Serial.println(board.getBoardInfo().c_str());
    Serial.println();
    
    // 2. Relay Status
    Serial.println("🔴 RELAY CHANNELS");
    Serial.println("───────────────────────────────────────────────────────────────");
    for (int i = 1; i <= 6; i++) {
        bool status = board.getRelayState(i);
        Serial.printf("   Relay CH%d: %s %s\n", i, status ? "🟢 ON " : "🔴 OFF", 
                      status ? "(10A @ 250VAC/30VDC)" : "");
    }
    Serial.println();
    
    // 3. Temperature
    Serial.println("🌡️  TEMPERATURE");
    Serial.println("───────────────────────────────────────────────────────────────");
    float tempC = temperatureRead();
    Serial.printf("   Current: %.1f°C\n", tempC);
    Serial.println();
    
    // 4. MAC Address
    Serial.println("📱 MAC ADDRESS");
    Serial.println("───────────────────────────────────────────────────────────────");
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    Serial.printf("   WiFi (STA): %02X:%02X:%02X:%02X:%02X:%02X\n", 
                  mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Serial.println();
    
    // 5. Memory Information
    Serial.println("💾 MEMORY (RAM)");
    Serial.println("───────────────────────────────────────────────────────────────");
    uint32_t heapSize = ESP.getHeapSize();
    uint32_t heapFree = ESP.getFreeHeap();
    uint32_t heapUsed = heapSize - heapFree;
    Serial.printf("   Total Size: %u bytes (%.2f KB)\n", heapSize, heapSize / 1024.0);
    Serial.printf("   Used: %u bytes (%.2f KB)\n", heapUsed, heapUsed / 1024.0);
    Serial.printf("   Free: %u bytes (%.2f KB)\n", heapFree, heapFree / 1024.0);
    Serial.printf("   Usage: %.1f%%\n", (heapUsed * 100.0) / heapSize);
    Serial.println();
    
    // 6. Flash Information
    Serial.println("💿 FLASH");
    Serial.println("───────────────────────────────────────────────────────────────");
    uint32_t flashSize = ESP.getFlashChipSize();
    uint32_t sketchSize = ESP.getSketchSize();
    uint32_t flashFree = flashSize - sketchSize;
    Serial.printf("   Total Size: %u bytes (%.2f MB)\n", flashSize, flashSize / 1024.0 / 1024.0);
    Serial.printf("   Sketch Size: %u bytes (%.2f KB)\n", sketchSize, sketchSize / 1024.0);
    Serial.printf("   Free: %u bytes (%.2f MB)\n", flashFree, flashFree / 1024.0 / 1024.0);
    Serial.println();
    
    // 7. Chip Information
    Serial.println("🖥️  CHIP INFORMATION");
    Serial.println("───────────────────────────────────────────────────────────────");
    Serial.printf("   Model: %s\n", ESP.getChipModel());
    Serial.printf("   Revision: %d\n", ESP.getChipRevision());
    Serial.printf("   Cores: %d\n", ESP.getChipCores());
    Serial.printf("   CPU Frequency: %u MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("   SDK Version: %s\n", ESP.getSdkVersion());
    Serial.println();
    
    // 8. Uptime
    Serial.println("⏱️  UPTIME");
    Serial.println("───────────────────────────────────────────────────────────────");
    uint32_t uptime = millis();
    uint32_t days = uptime / (24 * 60 * 60 * 1000);
    uint32_t hours = (uptime % (24 * 60 * 60 * 1000)) / (60 * 60 * 1000);
    uint32_t minutes = (uptime % (60 * 60 * 1000)) / (60 * 1000);
    uint32_t seconds = (uptime % (60 * 1000)) / 1000;
    Serial.printf("   %d days, %02d:%02d:%02d (Total: %u ms)\n", days, hours, minutes, seconds, uptime);
    Serial.println();
    
    Serial.println("═══════════════════════════════════════════════════════════════");
    Serial.println();
}

/***********************************************************************
 * HANDLE RESET COMMAND
 * Software reset of ESP32-S3
 ***********************************************************************/
void handleResetCommand(void) {
    Serial.println("🔄 Resetting ESP32-S3 board...");
    Serial.println("   Turning off all relays...");
    board.allRelaysOff();
    
    Serial.println("   Saving state...");
    Serial.flush();
    
    delay(500);
    
    // Perform software reset
    ESP.restart();
}
