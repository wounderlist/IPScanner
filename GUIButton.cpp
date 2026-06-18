#include "GUIButton.h"

GUIButton::GUIButton(int x, int y, int w, int h, const std::string& text, int id)
    : m_id(id), m_text(text) {
    m_x = x; m_y = y; m_width = w; m_height = h;
}

void GUIButton::Create(HWND parent, HINSTANCE hInst) {
    m_hWnd = CreateWindowA("BUTTON", m_text.c_str(),
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        m_x, m_y, m_width, m_height,
        parent, (HMENU)(INT_PTR)m_id, hInst, NULL);
}