#include "MainWindow.h"
#include "NetworkScanner.h"
#include "GUIButton.h"
#include "GUIEdit.h"
#include "GUILabel.h"
#include "resource.h"
#include <string>
#include <thread>
#include <commctrl.h>

// Глобальные переменные больше не нужны, используем члены класса

#define COLOR_BG RGB(240, 240, 240)
#define COLOR_TEXT RGB(50, 50, 50)

MainWindow::MainWindow(HINSTANCE hInst)
    : m_hInst(hInst), m_hWnd(NULL), m_hListView(NULL), m_hStatusBar(NULL),
    m_editStartIP(nullptr), m_editEndIP(nullptr), m_editRange(nullptr),
    m_btnScanRange(nullptr), m_btnScanAround(nullptr), m_btnStop(nullptr),
    m_scanner(nullptr), m_scanThread(nullptr),
    m_scanning(false), m_totalScanned(0), m_activeFound(0) {
}

MainWindow::~MainWindow() {
    m_scanning = false;
    if (m_scanThread) {
        if (m_scanThread->joinable()) {
            m_scanThread->join();
        }
        delete m_scanThread;
    }
    if (m_scanner) delete m_scanner;
    delete m_editStartIP;
    delete m_editEndIP;
    delete m_editRange;
    delete m_btnScanRange;
    delete m_btnScanAround;
    delete m_btnStop;
}

bool MainWindow::Create() {
    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = m_hInst;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "NetworkScannerClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon = LoadIcon(m_hInst, MAKEINTRESOURCE(IDI_MAIN_ICON));

    if (!RegisterClassA(&wc)) {
        MessageBoxA(NULL, "Window Registration Failed!", "Error", MB_ICONERROR);
        return false;
    }

    m_hWnd = CreateWindowA(
        "NetworkScannerClass",
        "Network Scanner",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        CW_USEDEFAULT, CW_USEDEFAULT, 600, 500,
        NULL, NULL, m_hInst, this
    );

    if (!m_hWnd) {
        MessageBoxA(NULL, "Window Creation Failed!", "Error", MB_ICONERROR);
        return false;
    }

    return true;
}

void MainWindow::Show(int nCmdShow) {
    ShowWindow(m_hWnd, nCmdShow);
    UpdateWindow(m_hWnd);
}

void MainWindow::CreateControls() {
    m_scanner = new NetworkScanner();
    std::string myIP = m_scanner->get_my_ip();

    GUILabel* lblMyIP = new GUILabel(10, 10, 300, 20, "My IP: " + myIP);
    lblMyIP->Create(m_hWnd, m_hInst);

    GUILabel* lblStartIP = new GUILabel(10, 40, 80, 20, "Start IP:");
    lblStartIP->Create(m_hWnd, m_hInst);

    m_editStartIP = new GUIEdit(90, 38, 140, 22, "", 101);
    m_editStartIP->Create(m_hWnd, m_hInst);

    GUILabel* lblEndIP = new GUILabel(240, 40, 60, 20, "End IP:");
    lblEndIP->Create(m_hWnd, m_hInst);

    m_editEndIP = new GUIEdit(300, 38, 140, 22, "", 102);
    m_editEndIP->Create(m_hWnd, m_hInst);

    GUILabel* lblRange = new GUILabel(450, 40, 50, 20, "Range:");
    lblRange->Create(m_hWnd, m_hInst);

    m_editRange = new GUIEdit(500, 38, 60, 22, "30", 103);
    m_editRange->Create(m_hWnd, m_hInst);

    m_btnScanRange = new GUIButton(10, 70, 120, 25, "Scan Range", 201);
    m_btnScanRange->Create(m_hWnd, m_hInst);

    m_btnScanAround = new GUIButton(140, 70, 120, 25, "Scan Around Me", 202);
    m_btnScanAround->Create(m_hWnd, m_hInst);

    m_btnStop = new GUIButton(270, 70, 100, 25, "Stop", 203);
    m_btnStop->Create(m_hWnd, m_hInst);
    m_btnStop->Enable(false);

    m_hListView = CreateListView();

    m_hStatusBar = CreateWindowA(STATUSCLASSNAMEA, "Ready",
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0, m_hWnd, NULL, m_hInst, NULL);
}

HWND MainWindow::CreateListView() {
    HWND hListView = CreateWindowA(WC_LISTVIEWA, "",
        WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
        10, 100, 560, 300, m_hWnd, NULL, m_hInst, NULL);

    ListView_SetExtendedListViewStyle(hListView, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    LVCOLUMNA lvc = { 0 };
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    lvc.pszText = (LPSTR)"IP Address";
    lvc.cx = 150;
    ListView_InsertColumn(hListView, 0, &lvc);

    lvc.pszText = (LPSTR)"Computer Name";
    lvc.cx = 250;
    ListView_InsertColumn(hListView, 1, &lvc);

    lvc.pszText = (LPSTR)"Status";
    lvc.cx = 130;
    ListView_InsertColumn(hListView, 2, &lvc);

    SetWindowSubclass(hListView, ListViewProc, 0, 0);

    return hListView;
}

void MainWindow::AddResultToListView(const std::string& ip, const std::string& computerName, bool isAlive) {
    LVITEMA lvi = { 0 };
    lvi.mask = LVIF_TEXT;

    std::string status = isAlive ? "Alive" : "Dead";

    int index = ListView_GetItemCount(m_hListView);

    lvi.iItem = index;
    lvi.pszText = (LPSTR)ip.c_str();
    ListView_InsertItem(m_hListView, &lvi);

    ListView_SetItemText(m_hListView, index, 1, (LPSTR)computerName.c_str());
    ListView_SetItemText(m_hListView, index, 2, (LPSTR)status.c_str());

    SetItemColor(index, isAlive ? RGB(0, 128, 0) : RGB(255, 0, 0));

    ListView_EnsureVisible(m_hListView, index, FALSE);
}

void MainWindow::SetItemColor(int itemIndex, COLORREF color) {
    LVITEMA lvi = { 0 };
    lvi.iItem = itemIndex;
    lvi.mask = LVIF_PARAM;
    lvi.lParam = (LPARAM)color;
    ListView_SetItem(m_hListView, &lvi);
    ListView_RedrawItems(m_hListView, itemIndex, itemIndex);
}

LRESULT CALLBACK MainWindow::ListViewProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam,
    UINT_PTR uIdSubclass, DWORD_PTR dwRefData) {
    if (msg == WM_NOTIFY) {
        LPNMHDR pnmh = (LPNMHDR)lParam;
        if (pnmh->code == NM_CUSTOMDRAW) {
            LPNMLVCUSTOMDRAW lplvcd = (LPNMLVCUSTOMDRAW)lParam;

            switch (lplvcd->nmcd.dwDrawStage) {
            case CDDS_PREPAINT:
                return CDRF_NOTIFYITEMDRAW;

            case CDDS_ITEMPREPAINT: {
                LVITEMA lvi = { 0 };
                lvi.iItem = (int)lplvcd->nmcd.dwItemSpec;
                lvi.mask = LVIF_PARAM;
                if (ListView_GetItem(hWnd, &lvi)) {
                    COLORREF itemColor = (COLORREF)lvi.lParam;
                    if (itemColor != 0) {
                        lplvcd->clrText = itemColor;
                    }
                }
                return CDRF_NEWFONT;
            }
            }
        }
    }
    return DefSubclassProc(hWnd, msg, wParam, lParam);
}

void MainWindow::OnScanRange() {
    if (m_scanning) return;

    std::string sStartIP = m_editStartIP->GetTextA();
    std::string sEndIP = m_editEndIP->GetTextA();

    if (sStartIP.empty() || sEndIP.empty()) {
        MessageBoxA(m_hWnd, "Please enter start and end IP addresses", "Error", MB_OK | MB_ICONERROR);
        return;
    }

    std::string errorMsg;
    if (!m_scanner->validate_ip_range(sStartIP, sEndIP, errorMsg)) {
        MessageBoxA(m_hWnd, errorMsg.c_str(), "Invalid IP Range", MB_OK | MB_ICONERROR);
        return;
    }

    // Получаем список IP адресов для сканирования
    std::vector<std::string> ipList;
    m_scanner->get_scan_range(sStartIP, sEndIP, ipList);

    if (ipList.empty()) {
        MessageBoxA(m_hWnd, "No IP addresses to scan", "Error", MB_OK | MB_ICONERROR);
        return;
    }

    ListView_DeleteAllItems(m_hListView);

    m_scanning = true;
    m_btnScanRange->Enable(false);
    m_btnScanAround->Enable(false);
    m_btnStop->Enable(true);

    m_scanThread = new std::thread(ScanThreadProc, this, ipList);
    m_scanThread->detach();
}

void MainWindow::OnScanAroundMe() {
    if (m_scanning) return;

    std::string myIP = m_scanner->get_my_ip();
    std::string rangeStr = m_editRange->GetTextA();
    int iRange = atoi(rangeStr.c_str());

    std::string errorMsg;
    if (!m_scanner->validate_range_value(iRange, errorMsg)) {
        MessageBoxA(m_hWnd, errorMsg.c_str(), "Invalid Range", MB_OK | MB_ICONERROR);
        return;
    }

    // Получаем список IP адресов для сканирования
    std::vector<std::string> ipList;
    m_scanner->get_scan_range_around(myIP, iRange, ipList);

    ListView_DeleteAllItems(m_hListView);

    m_scanning = true;
    m_btnScanRange->Enable(false);
    m_btnScanAround->Enable(false);
    m_btnStop->Enable(true);

    m_scanThread = new std::thread(ScanThreadProc, this, ipList);
    m_scanThread->detach();
}

void MainWindow::OnStop() {
    m_scanning = false;
}

void MainWindow::OnScanComplete() {
    m_scanning = false;
    m_btnScanRange->Enable(true);
    m_btnScanAround->Enable(true);
    m_btnStop->Enable(false);

    std::string status = "Scan complete. Found " + std::to_string(m_activeFound) +
        " active host(s) out of " + std::to_string(m_totalScanned);
    SendMessageA(m_hStatusBar, SB_SETTEXT, 0, (LPARAM)status.c_str());
}

void MainWindow::OnUpdateStatus(const std::string& status) {
    SendMessageA(m_hStatusBar, SB_SETTEXT, 0, (LPARAM)status.c_str());
}

void MainWindow::OnAddResult(const std::string& ip, const std::string& computerName, bool isAlive) {
    AddResultToListView(ip, computerName, isAlive);
}

void MainWindow::OnSize() {
    RECT rc;
    GetClientRect(m_hWnd, &rc);

    if (m_hListView) {
        SetWindowPos(m_hListView, NULL, 10, 100, rc.right - 20, rc.bottom - 130, SWP_NOZORDER);
    }

    if (m_hStatusBar) {
        SendMessage(m_hStatusBar, WM_SIZE, 0, 0);
    }
}

void MainWindow::ScanThreadProc(MainWindow* window, const std::vector<std::string>& ipList) {
    window->m_totalScanned = 0;
    window->m_activeFound = 0;

    for (const std::string& ip : ipList) {
        if (!window->m_scanning) break;

        // Отправляем статус в главный поток
        std::string status = "Scanning: " + ip + "...";
        PostMessage(window->m_hWnd, WM_UPDATE_STATUS, 0, (LPARAM)new std::string(status));

        // Сканируем IP (это безопасно делать в фоновом потоке)
        ScanResult result = window->m_scanner->scan_single_ip(ip);

        // Отправляем результат в главный поток
        std::string* resultData = new std::string(result.ip + "\n" + result.computerName + "\n" + (result.isAlive ? "1" : "0"));
        PostMessage(window->m_hWnd, WM_ADD_RESULT, 0, (LPARAM)resultData);

        if (result.isAlive) {
            window->m_activeFound++;
        }
        window->m_totalScanned++;

        // Небольшая задержка
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    PostMessage(window->m_hWnd, WM_SCAN_COMPLETE, 0, 0);
}

LRESULT CALLBACK MainWindow::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    MainWindow* window = nullptr;

    if (msg == WM_CREATE) {
        CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
        window = (MainWindow*)cs->lpCreateParams;
        SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)window);
        window->m_hWnd = hWnd;
        window->CreateControls();
        return 0;
    }

    window = (MainWindow*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
    if (!window) return DefWindowProc(hWnd, msg, wParam, lParam);

    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 201: window->OnScanRange(); break;
        case 202: window->OnScanAroundMe(); break;
        case 203: window->OnStop(); break;
        }
        return 0;

    case WM_UPDATE_STATUS: {
        if (lParam) {
            std::string* status = (std::string*)lParam;
            window->OnUpdateStatus(*status);
            delete status;
        }
        return 0;
    }

    case WM_ADD_RESULT: {
        if (lParam) {
            std::string* data = (std::string*)lParam;
            // Парсим данные
            size_t pos1 = data->find('\n');
            size_t pos2 = data->find('\n', pos1 + 1);
            if (pos1 != std::string::npos && pos2 != std::string::npos) {
                std::string ip = data->substr(0, pos1);
                std::string name = data->substr(pos1 + 1, pos2 - pos1 - 1);
                bool isAlive = (data->substr(pos2 + 1) == "1");
                window->OnAddResult(ip, name, isAlive);
            }
            delete data;
        }
        return 0;
    }

    case WM_SCAN_COMPLETE:
        window->OnScanComplete();
        return 0;

    case WM_SIZE:
        window->OnSize();
        return 0;

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, COLOR_BG);
        SetTextColor(hdc, COLOR_TEXT);
        return (LRESULT)GetStockObject(DC_BRUSH);
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hWnd, msg, wParam, lParam);
}