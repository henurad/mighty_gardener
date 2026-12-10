#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

#include "communication/gsm-serial-port.h"
#include "communication/serial-port.h"
#include "communication/sms-manager.h"
#include "config/app-config.h"
#include "control/relay-scheduler.h"
#include "hardware/dht11-sensor.h"
#include "hardware/light-sensor.h"
#include "hardware/relay.h"
#include "hardware/soil-moisture-sensor.h"

namespace {

SmsManager* sms_manager = nullptr;
SoilMoistureSensor* g_soil_sensor = nullptr;
LightSensor* g_light_sensor = nullptr;

class SoilSerialPort : public SerialPort {
 public:
  void OnReceived(const char* data, size_t size) override {
    if (g_soil_sensor != nullptr) {
      g_soil_sensor->ParseData(std::string(data, size));
    }
  }
};

class LightSerialPort : public SerialPort {
 public:
  void OnReceived(const char* data, size_t size) override {
    if (g_light_sensor != nullptr) {
      g_light_sensor->ParseData(std::string(data, size));
    }
  }
};

void DoAction(const std::string& phone_number, const std::string& msg) {
  if (msg == "callme") {
    sms_manager->Call(phone_number);
  } else if (msg == "ping") {
    sms_manager->SendReply("pong", phone_number);
  } else if (msg == "rstgsm") {
    sms_manager->ResetGsm();
  } else if (msg == "v1 on") {
    sms_manager->SendReply("valve1 opened", phone_number);
  } else if (msg == "v1 off") {
    sms_manager->SendReply("valve1 closed", phone_number);
  } else if (msg == "v2 on") {
    sms_manager->SendReply("valve2 opened", phone_number);
  } else if (msg == "v2 off") {
    sms_manager->SendReply("valve2 closed", phone_number);
  } else if (msg == "status") {
    // TODO: report system status.
  } else if (msg == "reboot") {
    sms_manager->SendReply("Rebooting system...", phone_number);
    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::system("sudo reboot");
  } else if (msg == "help") {
    const std::string help_message =
        "Available commands:\n"
        "callme - Call your number\n"
        "ping - Check if system is responsive\n"
        "rstgsm - Reset GSM module\n"
        "v1 on/off - Open/Close valve 1\n"
        "v2 on/off - Open/Close valve 2\n"
        "status - Get system status\n"
        "reboot - Reboot the system\n"
        "help - Show this help message";
    sms_manager->SendReply(help_message, phone_number);
  } else {
    sms_manager->SendReply("Unknown command: " + msg, phone_number);
  }
}

}  // namespace

int main() {
  const AppConfig config = LoadAppConfig();

  SmsManager sms_manager_instance;
  sms_manager = &sms_manager_instance;
  GsmSerialPort serial_port(sms_manager);
  if (!serial_port.Open(config.serial_port.c_str(), config.baud_rate)) {
    return 1;
  }

  sms_manager->Setup(&serial_port);
  sms_manager->SetAction(DoAction);
  sms_manager->RunStartupSync();

  Relay sun_light_relay(config.sun_light_relay_gpio, true);
  Relay heater_relay(config.heater_relay_gpio, true);
  Relay watering_relay(config.watering_relay_gpio, true);
  RelayScheduler relay_scheduler(serial_port, sun_light_relay, heater_relay,
                                 watering_relay);
  relay_scheduler.Start();

  Dht11Sensor dht(config.dht_gpio);
  if (!dht.Initialize()) {
    return 1;
  }

  dht.StartMonitoring(5);

  SoilSerialPort soil_serial_port;
  SoilMoistureSensor soil_sensor(&soil_serial_port,
                                 config.soil_moisture_raw_dry,
                                 config.soil_moisture_raw_wet);
  bool soil_enabled = false;
  if (!config.soil_moisture_serial_port.empty()) {
    g_soil_sensor = &soil_sensor;
    if (soil_serial_port.Open(config.soil_moisture_serial_port.c_str(),
                              config.soil_moisture_baud_rate)) {
      soil_sensor.StartMonitoring(5);
      soil_enabled = true;
    } else {
      g_soil_sensor = nullptr;
    }
  }

  LightSerialPort light_serial_port;
  LightSensor light_sensor(&light_serial_port, config.light_raw_dark,
                           config.light_raw_bright);
  bool light_enabled = false;
  if (!config.light_serial_port.empty()) {
    g_light_sensor = &light_sensor;
    if (light_serial_port.Open(config.light_serial_port.c_str(),
                               config.light_baud_rate)) {
      light_sensor.StartMonitoring(5);
      light_enabled = true;
    } else {
      g_light_sensor = nullptr;
    }
  }

  while (serial_port.IsOpen()) {
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  dht.StopMonitoring();
  dht.Join();
  dht.Shutdown();

  if (soil_enabled) {
    soil_sensor.StopMonitoring();
    soil_sensor.Join();
    soil_serial_port.Close();
  }
  g_soil_sensor = nullptr;

  if (light_enabled) {
    light_sensor.StopMonitoring();
    light_sensor.Join();
    light_serial_port.Close();
  }
  g_light_sensor = nullptr;
  relay_scheduler.Join();

  sms_manager = nullptr;
  return 0;
}
