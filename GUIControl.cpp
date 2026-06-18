#include "GUIControl.h"

GUIControl::GUIControl() : m_hWnd(NULL), m_x(0), m_y(0), m_width(0), m_height(0) {}

GUIControl::~GUIControl() {}

HWND GUIControl::GetHandle() {
    return m_hWnd;
}

void GUIControl::SetText(const std::string& text) {
    SetWindowTextA(m_hWnd, text.c_str());
}

std::string GUIControl::GetTextA() {
    char buffer[256];
    GetWindowTextA(m_hWnd, buffer, 256);
    return std::string(buffer);
}

void GUIControl::Enable(bool enable) {
    EnableWindow(m_hWnd, enable);
}

void GUIControl::Show(bool show) {
    ShowWindow(m_hWnd, show ? SW_SHOW : SW_HIDE);
}