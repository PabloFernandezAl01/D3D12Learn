#pragma once

#include <chrono>

class EngineTimer
{
	using Clock = std::chrono::steady_clock;

public:

	EngineTimer();
	
	void Reset();
	void Tick();

	double RealDeltaTime() const;
	double RealTimeSinceStart() const;

private:

	Clock::time_point startTime{};
	Clock::time_point previousTime{};

	double deltaTime;
	long long unsigned int frameCount;

};
