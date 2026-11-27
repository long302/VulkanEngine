#pragma once
#include<thread>
#include<chrono>
class Timer
{
private:
	std::chrono::time_point<std::chrono::high_resolution_clock> m_p1;
	std::chrono::time_point<std::chrono::high_resolution_clock> m_p2;
public:
	Timer() {};
	~Timer() {};
	void SetPoint1() { m_p1 = std::chrono::high_resolution_clock::now(); }
	void SetPoint2() { m_p2 = std::chrono::high_resolution_clock::now(); }
	float GetDurationBySeconds()
	{
		return std::chrono::duration <float> (m_p2 - m_p1).count();
	}
};