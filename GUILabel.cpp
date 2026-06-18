#include "GUILabel.h"

GUILabel::GUILabel(int x, int y, int w, int h, const std::string& text)
    : m_text(text) {
    m_x = x; m_y = y; m_width = w; m_height = h;
}

void GUILabel::Create(HWND parent, HINSTANCE hInst) {
    m_hWnd = CreateWindowA("STATIC", m_text.c_str(),
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        m_x, m_y, m_width, m_height,
        parent, NULL, hInst, NULL);
}