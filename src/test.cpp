#include <iostream>
#include <hardware/relay.h>
#include <chrono>
#include <ctime>
#include <thread>

int main() {
	std::cout << "Hello test" << std::endl;
	Relay t(23, true);
	t.TurnOn();
	
	

	Relay rel(24, true);
	rel.TurnOn();
  while (true) {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    const int hour = local.tm_hour;
    const int minute = local.tm_min;

    if (hour == 19 && minute < 1) {
	std::cout << "TurnOn()" << std::endl;
      rel.TurnOn();
      std::this_thread::sleep_for(std::chrono::seconds(30));
	    std::cout << "TurnOff()" << std::endl;
      rel.TurnOff();

      std::this_thread::sleep_for(std::chrono::seconds(30));
    } else {
      rel.TurnOff();
    }

    std::this_thread::sleep_for(std::chrono::seconds(10));
  }

	return 0;
}
