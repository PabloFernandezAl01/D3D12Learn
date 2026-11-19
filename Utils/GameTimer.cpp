#include "Globals.h"
#include "GameTimer.h"

GameTimer::GameTimer()
{
	Reset();
}

void GameTimer::Reset()
{
	realDeltaTime = 0.0;
	deltaTime = 0.0;
	fixedDeltaTime = 0.02; // For now 20ms
	time = 0.0;
	scale = 1.0f;
	playing = false;
	playOneFrame = false;
	advanceThisFrame = false;
}

void GameTimer::Update(double realDeltaTime)
{
	this->realDeltaTime = realDeltaTime;

	advanceThisFrame = playing || playOneFrame;
	deltaTime = advanceThisFrame ? realDeltaTime * scale : 0.0;
	time += deltaTime;

	playOneFrame = false;
}

void GameTimer::Play()
{
	playing = true;
	playOneFrame = false;
}

void GameTimer::Stop()
{
	playing = false;
	playOneFrame = false;
}

void GameTimer::PlayOneFrame()
{
	playOneFrame = true;
}
