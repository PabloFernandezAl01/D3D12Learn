#include "Globals.h"
#include "EngineTimer.h"
#include "GameTimer.h"

EngineTimer::EngineTimer()
{
	Reset();
}

void EngineTimer::Reset()
{
	startTime = Clock::now();
	previousTime = startTime;
	deltaTime = 0;
	frameCount = 0;
}

void EngineTimer::Tick() 
{
	// Query the clock
	auto currentTime = Clock::now();

	// Calculate the difference
	deltaTime = std::chrono::duration<double>(currentTime - previousTime).count();

	// Update the previous time
	previousTime = currentTime;

	// Increment frame count
	++frameCount;
}

double EngineTimer::RealDeltaTime() const
{
	return deltaTime;
}

double EngineTimer::RealTimeSinceStart() const
{
	// Query the clock
	auto currentTime = Clock::now();

	// Calculate the difference since the start
	return std::chrono::duration<double>(currentTime - startTime).count();
}
