#pragma once

#include "GUIControl.h"
#include <string>

class GUIEdit : public GUIControl {
    int m_id;
    bool m_readOnly;
    std::string m_text;

public:
    GUIEdit(int x, int y, int w, int h, const std::string& text, int id, bool readOnly = false);
    void Create(HWND parent, HINSTANCE hInst) override;
};