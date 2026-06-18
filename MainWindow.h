#pragma once

#include <windows.h>
#include <commctrl.h>
#include <string>
#include <thread>
#include <mutex>
#include <vector>
#include <atomic>

class NetworkScanner;
class GUIEdit;
class GUIButton;

#define WM_UPDATE_STATUS (WM_USER + 2)
#define WM_ADD_RESULT (WM_USER + 3)
#define WM_SCAN_COMPLETE (WM_USER + 4)

class MainWindow {
private:
    HINSTANCE m_hInst;
    HWND m_hWnd;
    HWND m_hListView;
    HWND m_hStatusBar;

    GUIEdit* m_editStartIP;
    GUIEdit* m_editEndIP;
    GUIEdit* m_editRange;
    GUIButton* m_btnScanRange;
    GUIButton* m_btnScanAround;
    GUIButton* m_btnStop;

    NetworkScanner* m_scanner;
    std::thread* m_scanThread;

    std::atomic<bool> m_scanning;
    std::atomic<int> m_totalScanned;
    std::atomic<int> m_activeFound;

    void CreateControls();
    HWND CreateListView();
    void AddResultToListView(const std::string& ip, const std::string& computerName, bool isAlive);
    void SetItemColor(int itemIndex, COLORREF color);

    static LRESULT CALLBACK ListViewProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam,
        UINT_PTR uIdSubclass, DWORD_PTR dwRefData);
    void OnScanRange();
    void OnScanAroundMe();
    void OnStop();
    void OnScanComplete();
    void OnUpdateStatus(const std::string& status);
    void OnAddResult(const std::string& ip, const std::string& computerName, bool isAlive);
    void OnSize();

    static void ScanThreadProc(MainWindow* window, const std::vector<std::string>& ipList);

public:
    MainWindow(HINSTANCE hInst);
    ~MainWindow();

    bool Create();
    void Show(int nCmdShow);

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    HWND GetHandle() const { return m_hWnd; }
};