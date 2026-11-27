#pragma once
#include<memory>
enum class WindowType
{
	NONE,
	SDL
};
class MyWindow
{
protected:
	void* m_window = nullptr;
	bool had_created{ false };
	WindowType m_type = WindowType::NONE;
public:
	virtual bool Init() = 0;
	virtual void CreateMyWindow(const char* title, int width,int height, unsigned long long flags) = 0;
	virtual void DeleteMyWindow() = 0;
	
	template <typename T>
	T* GetWindow() { return static_cast<T*>(m_window); }

	//need to set up m_type in any Window derived
	WindowType GetType() { return m_type; }
	virtual ~MyWindow()
	{
		if (!m_window)
		{
			delete m_window;
		}
	}
};
using WindowPointer = std::shared_ptr<MyWindow>;
