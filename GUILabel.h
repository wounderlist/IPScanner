#pragma once

#include "GUIControl.h"
#include <string>

class GUILabel : public GUIControl {
    std::string m_text;

public:
    GUILabel(int x, int y, int w, int h, const std::string& text);
    void Create(HWND parent, HINSTANCE hInst) override;
};