#include <windows.h>
#include <vector>
#include <string>
#include <sstream>

static const int WINDOW_WIDTH = 800;
static const int WINDOW_HEIGHT = 480;
static const int PEG_COUNT = 3;
static const int DISK_HEIGHT = 24;
static const int BASE_Y = 420;
static const int PEG_WIDTH = 12;
static const int PEG_HEIGHT = 260;
static const int LEFT_MARGIN = 120;
static const int PEG_SPACING = 210;

std::vector<int> pegs[PEG_COUNT];
int disks = 6;
int selectedPeg = -1;
int moveCount = 0;
bool showInfoPanel = false;

enum Difficulty { Easy, Medium, Hard };
Difficulty difficulty = Medium;
std::wstring hintMessage;

// Info button rectangle (bottom right)
RECT infoButtonRect = { WINDOW_WIDTH - 60, WINDOW_HEIGHT - 100, WINDOW_WIDTH - 10, WINDOW_HEIGHT - 50 };

COLORREF diskColors[] = {
    RGB(210, 50, 50),
    RGB(50, 170, 50),
    RGB(50, 100, 210),
    RGB(210, 170, 50),
    RGB(170, 50, 210),
    RGB(50, 170, 170),
    RGB(200, 120, 60),
    RGB(120, 180, 225)
};

const wchar_t* GetDifficultyName(Difficulty difficulty)
{
    switch (difficulty) {
    case Easy: return L"Kolay";
    case Medium: return L"Orta";
    case Hard: return L"Zor";
    default: return L"Bilinmiyor";
    }
}

int GetOptimalMoves(int count)
{
    return (1 << count) - 1;
}

void ResetGame(int count)
{
    disks = count;
    moveCount = 0;
    selectedPeg = -1;
    hintMessage = L"Oyun başlatıldı.";

    if (count <= 4)
        difficulty = Easy;
    else if (count == 5)
        difficulty = Medium;
    else
        difficulty = Hard;

    for (int i = 0; i < PEG_COUNT; ++i)
        pegs[i].clear();

    for (int size = disks; size >= 1; --size)
        pegs[0].push_back(size);
}

int GetPegIndex(int x)
{
    for (int i = 0; i < PEG_COUNT; ++i) {
        int pegCenter = LEFT_MARGIN + i * PEG_SPACING;
        if (x >= pegCenter - 80 && x <= pegCenter + 80)
            return i;
    }
    return -1;
}

void DrawTextCentered(HDC hdc, const std::wstring& text, int x, int y)
{
    SIZE size;
    GetTextExtentPoint32W(hdc, text.c_str(), (int)text.size(), &size);
    TextOutW(hdc, x - size.cx / 2, y, text.c_str(), (int)text.size());
}

void DrawInfoButton(HDC hdc)
{
    // Draw button background
    HBRUSH brush = CreateSolidBrush(RGB(100, 150, 200));
    FillRect(hdc, &infoButtonRect, brush);
    DeleteObject(brush);
    
    // Draw button border
    FrameRect(hdc, &infoButtonRect, (HBRUSH)GetStockObject(BLACK_BRUSH));
    
    // Draw info icon text
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawTextCentered(hdc, L"?", (infoButtonRect.left + infoButtonRect.right) / 2, 
                    (infoButtonRect.top + infoButtonRect.bottom) / 2 - 5);
}

void DrawInfoPanel(HDC hdc, HWND hwnd)
{
    if (!showInfoPanel) return;
    
    RECT panelRect = { 150, 150, 650, 320 };
    
    // Semi-transparent overlay (using a light gray background)
    HBRUSH panelBrush = CreateSolidBrush(RGB(240, 240, 245));
    FillRect(hdc, &panelRect, panelBrush);
    DeleteObject(panelBrush);
    
    // Draw border
    HPEN pen = CreatePen(PS_SOLID, 2, RGB(80, 120, 180));
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    FrameRect(hdc, &panelRect, (HBRUSH)GetStockObject(BLACK_BRUSH));
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
    
    // Draw title
    SetTextColor(hdc, RGB(0, 0, 0));
    SetBkMode(hdc, TRANSPARENT);
    
    HFONT hFont = CreateFontW(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH, L"Arial");
    HFONT oldFont = (HFONT)SelectObject(hdc, hFont);
    
    DrawTextCentered(hdc, L"Bilgiler", 400, 170);
    
    SelectObject(hdc, oldFont);
    DeleteObject(hFont);
    
    // Draw info content with normal font
    hFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       DEFAULT_QUALITY, DEFAULT_PITCH, L"Arial");
    SelectObject(hdc, hFont);
    
    TextOutW(hdc, 180, 210, L"Yapım Evi :", 12);
    TextOutW(hdc, 280, 210, L"Deha Kaan Togan", 15);
    
    TextOutW(hdc, 180, 245, L"Sınıf :", 7);
    TextOutW(hdc, 280, 245, L"7/D", 3);
    
    SelectObject(hdc, oldFont);
    DeleteObject(hFont);
    
    // Draw close instruction
    SetTextColor(hdc, RGB(100, 100, 100));
    hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       DEFAULT_QUALITY, DEFAULT_PITCH, L"Arial");
    SelectObject(hdc, hFont);
    DrawTextCentered(hdc, L"Kapatmak için herhangi bir yere tıklayın", 400, 285);
    SelectObject(hdc, oldFont);
    DeleteObject(hFont);
}

void RenderScene(HDC hdc, HWND hwnd)
{
    RECT client;
    GetClientRect(hwnd, &client);

    FillRect(hdc, &client, (HBRUSH)(COLOR_WINDOW + 1));

    for (int i = 0; i < PEG_COUNT; ++i) {
        int x = LEFT_MARGIN + i * PEG_SPACING;
        RECT pegRect = { x - PEG_WIDTH / 2, BASE_Y - PEG_HEIGHT, x + PEG_WIDTH / 2, BASE_Y };
        HBRUSH brush = CreateSolidBrush(RGB(80, 80, 80));
        FillRect(hdc, &pegRect, brush);
        DeleteObject(brush);
    }

    for (int i = 0; i < PEG_COUNT; ++i) {
        int pegCenter = LEFT_MARGIN + i * PEG_SPACING;
        int y = BASE_Y - DISK_HEIGHT;
        for (int diskIndex = 0; diskIndex < (int)pegs[i].size(); ++diskIndex) {
            int size = pegs[i][diskIndex];
            int width = 40 + size * 24;
            RECT diskRect = { pegCenter - width / 2, y - DISK_HEIGHT + 4, pegCenter + width / 2, y + 4 };
            HBRUSH brush = CreateSolidBrush(diskColors[size % _countof(diskColors)]);
            FillRect(hdc, &diskRect, brush);
            DeleteObject(brush);
            FrameRect(hdc, &diskRect, (HBRUSH)GetStockObject(BLACK_BRUSH));
            y -= DISK_HEIGHT;
        }
    }

    std::wostringstream status;
    status << L"Zorluk: " << GetDifficultyName(difficulty)
           << L"   Disk sayısı: " << disks
           << L"   Hamle: " << moveCount
           << L"   En az hamle: " << GetOptimalMoves(disks);

    SetTextColor(hdc, RGB(40, 40, 40));
    SetBkMode(hdc, TRANSPARENT);
    DrawTextCentered(hdc, status.str(), WINDOW_WIDTH / 2, 20);
    DrawTextCentered(hdc, L"1-Kolay(4) 2-Orta(5) 3-Zor(6) 4/5/6-Disk sayısı R-Yeniden", WINDOW_WIDTH / 2, 45);

    std::wostringstream analysis;
    if (moveCount == 0) {
        analysis << L"Oyuna başlamaya hazır.";
    } else {
        int optimal = GetOptimalMoves(disks);
        int diff = moveCount - optimal;
        if (diff == 0)
            analysis << L"Mükemmel! Optimal hamle sayısına ulaştın.";
        else if (diff <= 2)
            analysis << L"Çok iyi! Optimuma çok yaklaşmışsın.";
        else
            analysis << L"Daha iyi oyna: optimal " << optimal << L" hamle.";
    }
    DrawTextCentered(hdc, analysis.str(), WINDOW_WIDTH / 2, 65);
    DrawTextCentered(hdc, hintMessage, WINDOW_WIDTH / 2, 85);

    for (int i = 0; i < PEG_COUNT; ++i) {
        std::wostringstream label;
        label << L"Kule " << (i + 1);
        DrawTextCentered(hdc, label.str(), LEFT_MARGIN + i * PEG_SPACING, BASE_Y + 20);
    }
    
    // Draw info button
    DrawInfoButton(hdc);
    
    // Draw info panel if active
    DrawInfoPanel(hdc, hwnd);
}

bool AttemptMove(int from, int to)
{
    if (from < 0 || to < 0 || from >= PEG_COUNT || to >= PEG_COUNT)
        return false;
    if (from == to) {
        hintMessage = L"Seçim iptal edildi.";
        return false;
    }
    if (pegs[from].empty()) {
        hintMessage = L"Kaynak kulede disk yok.";
        return false;
    }
    if (!pegs[to].empty() && pegs[from].back() > pegs[to].back()) {
        hintMessage = L"Yanlış: daha büyük disk daha küçük bir diskin üstüne konamaz.";
        return false;
    }

    pegs[to].push_back(pegs[from].back());
    pegs[from].pop_back();
    moveCount++;
    hintMessage = L"Taşıma başarılı.";
    return true;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE:
        ResetGame(disks);
        return 0;

    case WM_LBUTTONDOWN: {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        
        // Check if panel is open - close it on any click (except on button)
        if (showInfoPanel) {
            RECT panelRect = { 150, 150, 650, 320 };
            if (PtInRect(&panelRect, { x, y })) {
                // Click inside panel - close it
                showInfoPanel = false;
                InvalidateRect(hwnd, nullptr, TRUE);
                return 0;
            }
        }
        
        // Check if click is on info button
        if (PtInRect(&infoButtonRect, { x, y })) {
            showInfoPanel = !showInfoPanel;
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }
        
        // Normal game logic - only if panel is not open
        if (showInfoPanel) {
            showInfoPanel = false;
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }
        
        int peg = GetPegIndex(x);
        if (peg >= 0) {
            if (selectedPeg < 0) {
                selectedPeg = peg;
                hintMessage = std::wstring(L"Kaynak seçildi: ") + std::to_wstring(peg + 1);
            } else {
                if (peg == selectedPeg) {
                    selectedPeg = -1;
                    hintMessage = L"Seçim iptal edildi.";
                } else if (AttemptMove(selectedPeg, peg)) {
                    selectedPeg = -1;
                    if (pegs[2].size() == (size_t)disks) {
                        MessageBoxW(hwnd, L"Tebrikler! Oyunu bitirdiniz.", L"Tower of Hanoi", MB_OK | MB_ICONINFORMATION);
                    }
                }
            }
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        return 0;
    }

    case WM_KEYDOWN:
        switch (wParam) {
        case 'R':
            ResetGame(disks);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case '1':
            ResetGame(4);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case '2':
            ResetGame(5);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case '3':
            ResetGame(6);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case '4': case '5': case '6': {
            int count = wParam - '0';
            ResetGame(count);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        }
        }
        break;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RenderScene(hdc, hwnd);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"TowerOfHanoiWindowClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        CLASS_NAME,
        L"Tower of Hanoi - C++ Win32",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH, WINDOW_HEIGHT,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (hwnd == NULL)
        return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
