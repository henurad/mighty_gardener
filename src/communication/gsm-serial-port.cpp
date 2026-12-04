#include "communication/gsm-serial-port.h"

#include <cstdio>
#include <string>

#include "communication/sms-manager.h"

GsmSerialPort::GsmSerialPort(SmsManager* sms_manager)
    : sms_manager_(sms_manager) {}

void GsmSerialPort::OnReceived(const char* data, size_t size) {
  const std::string str(data, size);
  std::printf("%s", str.c_str());
  if (sms_manager_ != nullptr) {
    sms_manager_->ParseData(str);
  }
}
