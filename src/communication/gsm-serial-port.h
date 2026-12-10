#ifndef COMMUNICATION_GSM_SERIAL_PORT_H_
#define COMMUNICATION_GSM_SERIAL_PORT_H_

#include <cstddef>

#include "communication/serial-port.h"

class SmsManager;

class GsmSerialPort : public SerialPort {
 public:
  explicit GsmSerialPort(SmsManager* sms_manager);

  void OnReceived(const char* data, size_t size) override;

 private:
  SmsManager* sms_manager_;
};

#endif  // COMMUNICATION_GSM_SERIAL_PORT_H_
