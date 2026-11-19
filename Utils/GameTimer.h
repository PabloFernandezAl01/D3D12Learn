#pragma once

class GameTimer
{

public:

	GameTimer();

	void Reset();
	void Update(double realDeltaTime);

	inline double DeltaTime() const { return deltaTime; }
	inline double FixedDeltaTime() const { return fixedDeltaTime; }
	inline double Time() const { return time; }
	inline double Scale() const { return scale; }

	inline void SetScale(float scale) { this->scale = scale; }

	void Play();
	void Stop();
	void PlayOneFrame();

	inline bool IsPlaying() const { return playing; }
	inline bool ShouldUpdate() const { return advanceThisFrame; }

private:

	// Game time counter (If the game is paused, time will not increase)
	double time;

	// Real time passed between two ENGINE frames (Calculated by the Engine Timer)
	double realDeltaTime;

	// Time passed between to GAME frames (GAME frames, no ENGINE/APPLICATION frames)
	double deltaTime;

	// A fixed value (Configurable and will be used by the physics system)
	double fixedDeltaTime;

	// A value used to alterate the deltaTime (Increase/Decrease/Stop simulation)
	float scale;

	bool playing;
	bool playOneFrame;
	bool advanceThisFrame = false;

};
