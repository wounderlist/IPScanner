#include "GUIEdit.h"

GUIEdit::GUIEdit(int x, int y, int w, int h, const std::string& text, int id, bool readOnly)
    : m_id(id), m_readOnly(readOnly), m_text(text) {
    m_x = x; m_y = y; m_width = w; m_height = h;
}

void GUIEdit::Create(HWND parent, HINSTANCE hInst) {
    DWORD style = WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL;
    if (m_readOnly) style |= ES_READONLY;
    m_hWnd = CreateWindowA("EDIT", m_text.c_str(), style,
        m_x, m_y, m_width, m_height,
        parent, (HMENU)(INT_PTR)m_id, hInst, NULL);
}