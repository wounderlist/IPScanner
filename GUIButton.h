#pragma once

#include "GUIControl.h"
#include <string>

class GUIButton : public GUIControl {
    int m_id;
    std::string m_text;

public:
    GUIButton(int x, int y, int w, int h, const std::string& text, int id);
    void Create(HWND parent, HINSTANCE hInst) override;
};