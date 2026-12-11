#include <iostream>
#include <hardware/relay.h>
#include <chrono>
#include <ctime>
#include <thread>

int main() {
	std::cout << "Hello test" << std::endl;
	Relay t(23, true);
	t.TurnOn();
	std::this_thread::sleep_for(std::chrono::seconds(1));
	t.TurnOff();
	
	Relay rel(24, true);

	long long int watering_counter = 0;
	while (true) {
		const std::time_t now = std::time(nullptr);
		std::tm local{};
		localtime_r(&now, &local);
		const int hour = local.tm_hour;
		const int minute = local.tm_min;

		if (hour == 20 && minute == 1) {
			if(watering_counter % 3 == 0) {  /// Watering once per 3 days
				std::cout << "TurnOn()" << std::endl;
				rel.TurnOn();
			}
			watering_counter++;
		} else {
			rel.TurnOff();
		}
		
		std::this_thread::sleep_for(std::chrono::seconds(10));
	}

	return 0;
}

