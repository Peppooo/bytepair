#pragma once
#include <chrono>

using namespace std;

class timer {
	chrono::steady_clock::time_point start_timepoint;
	float elapsed_time = 0;
public:
	timer(bool auto_start = true) {
		if(auto_start) {
			start();
		}
	}
	inline void start() {
		start_timepoint = chrono::steady_clock::now();
	}
	inline float elapsed() {
		return (chrono::duration<float,nano>(chrono::steady_clock::now() - start_timepoint).count() * 1e-9);
	}
	inline float end() {
		elapsed_time = elapsed();
		start_timepoint = chrono::steady_clock::now();
		return elapsed_time;
	}
};