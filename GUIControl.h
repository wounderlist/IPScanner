#pragma once

#include <windows.h>
#include <string>

class GUIControl {
protected:
    HWND m_hWnd;
    int m_x, m_y, m_width, m_height;

public:
    GUIControl();
    virtual ~GUIControl();

    virtual void Create(HWND parent, HINSTANCE hInst) = 0;
    HWND GetHandle();

    void SetText(const std::string& text);
    std::string GetTextA();

    void Enable(bool enable);
    void Show(bool show);
};