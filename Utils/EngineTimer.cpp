#include "Globals.h"
#include "EngineTimer.h"

EngineTimer::EngineTimer()
{
	Start();
}

void EngineTimer::Start()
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

double EngineTimer::GetDeltaTime() const
{
	return deltaTime;
}

double EngineTimer::TimeSinceStart() const
{
	// Query the clock
	auto currentTime = Clock::now();

	// Calculate the difference since the start
	return std::chrono::duration<double>(currentTime - startTime).count();
}
