#include "vm.h"
#include "file_transfer.h" 
#include "driver/temperature_sensor.h" 
#include <vector> 

#define SD_CS 5


LGFX_Custom lcd;
LGFX_Sprite sprite(&lcd);
VirtualMachine vm;

// --- Hardware Pins ---
const int OS_BTN = 1;      
const int JOY_X_PIN = 2;   
const int SELECT_BTN = 7;  

// --- OS State Variables ---
bool in_wifi_mode = false;
bool needs_redraw = true;
uint16_t header_color = 0x07E0; 
temperature_sensor_handle_t temp_handle = NULL;

// --- Game Library & Viewport ---
std::vector<String> game_list; 
int menu_idx = 0;         
int window_top = 0;       
const int VISIBLE_GAMES = 9; 
const int ROW_HEIGHT = 13;

// ==========================================
// SYSTEM TELEMETRY HELPERS
// ==========================================

void init_temp_sensor() {
    temperature_sensor_config_t temp_sensor_config = TEMPERATURE_SENSOR_CONFIG_DEFAULT(-10, 80);
    if (temperature_sensor_install(&temp_sensor_config, &temp_handle) == ESP_OK) {
        temperature_sensor_enable(temp_handle);
    }
}

float get_cpu_temp() {
    float tsens_out = 0;
    if (temp_handle != NULL) temperature_sensor_get_celsius(temp_handle, &tsens_out);
    return tsens_out;
}

String get_sd_free_space() {
    uint64_t total = SD.totalBytes();
    uint64_t used = SD.usedBytes();
    if (total == 0) return "No SD";
    float free_mb = (total - used) / (1024.0 * 1024.0);
    return (free_mb > 1024) ? String(free_mb / 1024.0, 1) + "GB" : String((int)free_mb) + "MB";
}

// ==========================================
// OS VISUAL THEMING
// ==========================================
void pick_boot_color() {
  static const uint16_t palette[] = {0x07E0, 0x03EF, 0xF81F, 0xFDE0, 0x79FF, 0xFC08, 0x841F};
  header_color = palette[rand() % (sizeof(palette)/sizeof(palette[0]))];
}

// ==========================================
// SYSTEM SERVICES
// ==========================================
void init_sd_card() {
  SPI.end(); delay(50);
  SPI.begin(10, 4, 11, SD_CS); 
  if (!SD.begin(SD_CS, SPI, 1000000)) { 
    Serial.println("[CRITICAL] SD Fail");
  }
}

void scan_sd_for_games() {
    game_list.clear(); 
    File root = SD.open("/");
    if (!root) return;
    
    while (File entry = root.openNextFile()) {
        if (!entry.isDirectory()) {
            String filename = entry.name();
            if (filename.endsWith(".cvm")) {
                if (!filename.startsWith("/")) filename = "/" + filename;
                game_list.push_back(filename); 
            }
        }
        entry.close();
    }
    root.close(); 
}

// ==========================================
// OS GRAPHICAL LAUNCHER
// ==========================================
void draw_os_menu() {
    if (!needs_redraw) return;
    needs_redraw = false;

    sprite.fillScreen(0x0000); 
    
    // --- Header ---
    sprite.fillRect(0, 0, 128, 16, header_color); 
    sprite.setTextColor(0x0000); 
    sprite.setCursor(20, 4);
    sprite.print("CVM-OS 1.0");

    // --- Game List ---
    if (game_list.empty()) {
        sprite.setTextColor(0xFFFF);
        sprite.setCursor(10, 30);
        sprite.print("No files found");
    } else {
        int end_idx = min((int)game_list.size(), window_top + VISIBLE_GAMES);
        for (int i = window_top; i < end_idx; i++) {
            int y_pos = 20 + ((i - window_top) * ROW_HEIGHT);
            
            if (i == menu_idx) {
                sprite.fillRect(0, y_pos, 128, ROW_HEIGHT, 0xFFFF);
                sprite.setTextColor(0x0000); 
            } else {
                sprite.setTextColor(0xFFFF); 
            }
            
            String name = game_list[i];
            name.replace("/", "");
            name.replace(".cvm", ""); 
            
            sprite.setCursor(6, y_pos + 2);
            sprite.print(name);
        }

        // --- Optimized Scrollbar ---
        if (game_list.size() > VISIBLE_GAMES) {
            int scroll_h = 100;
            int bar_size = max(8, (VISIBLE_GAMES * scroll_h) / (int)game_list.size());
            int bar_pos = 20 + ((menu_idx * (scroll_h - bar_size)) / ((int)game_list.size() - 1));
            
            sprite.fillRect(125, 20, 2, scroll_h, 0x3186);
            sprite.fillRect(124, bar_pos, 4, bar_size, 0xFFFF);
        }
    }
    
    // --- Telemetry Footer ---
    sprite.fillRect(0, 144, 128, 16, 0x18C3); 
    sprite.setTextColor(0xBDD7);
    
    sprite.setCursor(4, 148);
    sprite.print((int)get_cpu_temp()); sprite.print("C");
    
    String free_space = get_sd_free_space();
    sprite.setCursor(124 - (free_space.length() * 6), 148);
    sprite.print(free_space);

    sprite.pushSprite(0, 0); 
}

void handle_os_inputs() {
    if (in_wifi_mode || game_list.empty()) return; 

    static unsigned long last_input = 0;
    if (millis() - last_input < 150) return;

    int joyX = analogRead(JOY_X_PIN);

    if (joyX < 800) {
        if (menu_idx > 0) {
            menu_idx--;
            if (menu_idx < window_top) window_top = menu_idx;
            needs_redraw = true;
            last_input = millis();
        }
    }
    else if (joyX > 3200) { 
        if (menu_idx < (int)game_list.size() - 1) {
            menu_idx++;
            if (menu_idx >= window_top + VISIBLE_GAMES) window_top++;
            needs_redraw = true;
            last_input = millis();
        }
    }
    
    if (digitalRead(SELECT_BTN) == LOW) {
        sprite.fillScreen(0x0000);
        sprite.pushSprite(0, 0);
        delay(200); 
        
        if (vm.load_cartridge(game_list[menu_idx].c_str())) {
            vm.run(); 
        }
        
        
        pinMode(SELECT_BTN, INPUT_PULLUP);
        pinMode(OS_BTN, INPUT_PULLUP);
        while (digitalRead(SELECT_BTN) == LOW) { delay(10); } 
        needs_redraw = true; 
    }
}

void load_wifi_from_sd() {
    File f = SD.open("/wifi.cfg");
    if (f) {
        String data = f.readStringUntil('\n');
        int commaIndex = data.indexOf(',');
        String ssid = data.substring(0, commaIndex);
        String pass = data.substring(commaIndex + 1);
        NetworkTransfer::start(ssid.c_str(), pass.c_str());
        f.close();
    }
}



void handle_wifi_toggle() {
    if (!in_wifi_mode) {
        if (digitalRead(OS_BTN) == LOW) {
            delay(500); 
            if (digitalRead(OS_BTN) == LOW) {
                in_wifi_mode = true;
                sprite.fillScreen(0x0019); 
                sprite.setTextColor(0xFFFF);
                sprite.setCursor(10, 40);
                sprite.print("WIFI MODE ACTIVE");
                sprite.setCursor(10, 60);
                sprite.print("Waiting for PC...");
                sprite.pushSprite(0, 0);
                load_wifi_from_sd();
            }
        }
    } 
    else {
        NetworkTransfer::handle();
        if (digitalRead(OS_BTN) == LOW) {
            delay(500); 
            if (digitalRead(OS_BTN) == LOW) {
                in_wifi_mode = false;
                NetworkTransfer::stop();
                while(digitalRead(OS_BTN) == LOW) yield(); 
                scan_sd_for_games(); 
                needs_redraw = true;
            }
        }
    }
}

// ==========================================
// MAIN BOOT
// ==========================================
void setup() {
  Serial.begin(115200);
  srand(esp_random());
  pick_boot_color();
  
  pinMode(OS_BTN, INPUT_PULLUP);
  pinMode(SELECT_BTN, INPUT_PULLUP);
  
  init_display();
  init_sd_card();
  init_temp_sensor();
  scan_sd_for_games();
}

void loop() {
  handle_wifi_toggle();
  if (!in_wifi_mode) {
      handle_os_inputs();
      static unsigned long last_tele = 0;
      if (millis() - last_tele > 10000) { 
          needs_redraw = true;
          last_tele = millis();
      }

      draw_os_menu();
  } else {
      NetworkTransfer::handle();
  }

  yield();
}