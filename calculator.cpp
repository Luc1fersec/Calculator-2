#include <windows.h>
#include <string>
#include <vector>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>

using namespace std;

// 全局变量
HWND hEdit;
HWND hComboFrom;  // 源进制下拉框
HWND hComboTo;    // 目标进制下拉框
HWND hBtnConvert; // 转换按钮
HWND hBtnDegRad;  // 角度/弧度切换按钮
vector<HWND> buttons;
wstring expression = L"";
bool isDegreeMode = true; // 默认为角度模式
const int BTN_SIZE = 55;
const int GAP = 6;
const int START_X = 10;
const int START_Y = 220;
const int WINDOW_WIDTH = 260;
const int WINDOW_HEIGHT = 510;

// 按钮标签（包含三角函数）
const wchar_t* btnLabels[7][4] = {
    {L"sin", L"cos", L"tan", L"√"},
    {L"asin", L"acos", L"atan", L"/"},
    {L"C", L"±", L"%", L"*"},
    {L"7", L"8", L"9", L"-"},
    {L"4", L"5", L"6", L"+"},
    {L"1", L"2", L"3", L"="},
    {L"0", L".", L"π", L""}
};

// 进制选项
const wchar_t* radixOptions[] = {L"二进制", L"八进制", L"十进制", L"十六进制"};
const int radixValues[] = {2, 8, 10, 16};

// 将字符串从指定进制转换为十进制
long long parseToDecimal(const wstring& str, int radix) {
    if (str.empty()) return 0;
    
    bool negative = false;
    size_t start = 0;
    if (str[0] == L'-') {
        negative = true;
        start = 1;
    }
    
    long long result = 0;
    long long multiplier = 1;
    
    for (int i = str.length() - 1; i >= (int)start; i--) {
        wchar_t c = str[i];
        int digit;
        
        if (c >= L'0' && c <= L'9') {
            digit = c - L'0';
        } else if (c >= L'A' && c <= L'F') {
            digit = c - L'A' + 10;
        } else if (c >= L'a' && c <= L'f') {
            digit = c - L'a' + 10;
        } else {
            continue;
        }
        
        if (digit >= radix) return 0;
        
        result += digit * multiplier;
        multiplier *= radix;
    }
    
    return negative ? -result : result;
}

// 将十进制转换为指定进制的字符串
wstring fromDecimal(long long num, int radix) {
    if (num == 0) return L"0";
    
    bool negative = false;
    if (num < 0) {
        negative = true;
        num = -num;
    }
    
    const wchar_t* hexChars = L"0123456789ABCDEF";
    wstring result = L"";
    
    while (num > 0) {
        result = hexChars[num % radix] + result;
        num /= radix;
    }
    
    if (negative) {
        result = L"-" + result;
    }
    
    return result;
}

// 计算阶乘
double factorial(double n) {
    if (n < 0) return NAN;
    if (n == 0 || n == 1) return 1;
    double result = 1;
    for (int i = 2; i <= (int)n; i++) {
        result *= i;
    }
    return result;
}

// 计算表达式结果（十进制）
double evaluateExpression(const wstring& expr) {
    wstring temp = expr;
    double result = 0;
    double currentNum = 0;
    wchar_t lastOp = L'+';
    
    int i = 0;
    bool isNegative = false;
    
    while (i < temp.length()) {
        wchar_t c = temp[i];
        
        if (c == L' ') {
            i++;
            continue;
        }
        
        if (c == L'-') {
            if (i == 0 || temp[i-1] == L'+' || temp[i-1] == L'-' || 
                temp[i-1] == L'*' || temp[i-1] == L'/') {
                isNegative = true;
                i++;
                continue;
            }
        }
        
        if (iswdigit(c) || c == L'.') {
            wstring numStr = L"";
            if (isNegative) {
                numStr += L'-';
                isNegative = false;
            }
            while (i < temp.length() && (iswdigit(temp[i]) || temp[i] == L'.')) {
                numStr += temp[i];
                i++;
            }
            currentNum = _wtof(numStr.c_str());
            
            switch (lastOp) {
                case L'+':
                    result += currentNum;
                    break;
                case L'-':
                    result -= currentNum;
                    break;
                case L'*':
                    result *= currentNum;
                    break;
                case L'/':
                    if (currentNum != 0) {
                        result /= currentNum;
                    } else {
                        return NAN;
                    }
                    break;
            }
        } else if (c == L'+' || c == L'*' || c == L'/') {
            lastOp = c;
            i++;
        } else if (c == L'-') {
            lastOp = L'-';
            i++;
        } else {
            i++;
        }
    }
    
    return result;
}

// 格式化数字字符串
wstring formatNumber(double num) {
    if (isnan(num)) return L"错误";
    if (isinf(num)) return L"无穷大";
    
    wstringstream ss;
    ss << fixed << setprecision(10) << num;
    wstring str = ss.str();
    
    size_t dotPos = str.find(L'.');
    if (dotPos != wstring::npos) {
        while (str.length() > 1 && str.back() == L'0') {
            str.pop_back();
        }
        if (!str.empty() && str.back() == L'.') {
            str.pop_back();
        }
    }
    return str;
}

// 窗口过程
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // 创建显示屏
            hEdit = CreateWindowExW(
                WS_EX_CLIENTEDGE,
                L"EDIT",
                L"",
                WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_READONLY,
                10, 10, WINDOW_WIDTH - 36, 45,
                hwnd,
                NULL,
                GetModuleHandle(NULL),
                NULL
            );
            HFONT hFont = CreateFontW(28, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, 0, 0, L"Arial");
            SendMessage(hEdit, WM_SETFONT, (WPARAM)hFont, 0);
            
            // 第一行：模式切换
            CreateWindowW(L"STATIC", L"模式:", 
                WS_CHILD | WS_VISIBLE,
                10, 65, 40, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
            
            // 角度/弧度切换按钮
            hBtnDegRad = CreateWindowW(L"BUTTON", L"角度 (Deg)",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                50, 62, 85, 26, hwnd, (HMENU)101, GetModuleHandle(NULL), NULL);
            HFONT modeFont = CreateFontW(11, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, L"Arial");
            SendMessage(hBtnDegRad, WM_SETFONT, (WPARAM)modeFont, 0);
            
            // 第二行：进制转换标签和下拉框
            CreateWindowW(L"STATIC", L"从:", 
                WS_CHILD | WS_VISIBLE,
                10, 95, 25, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
            
            // 源进制下拉框
            hComboFrom = CreateWindowW(L"COMBOBOX", NULL,
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                40, 92, 70, 100, hwnd, NULL, GetModuleHandle(NULL), NULL);
            HFONT comboFont = CreateFontW(11, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, L"Arial");
            SendMessage(hComboFrom, WM_SETFONT, (WPARAM)comboFont, 0);
            
            CreateWindowW(L"STATIC", L"到:", 
                WS_CHILD | WS_VISIBLE,
                120, 95, 20, 20, hwnd, NULL, GetModuleHandle(NULL), NULL);
            
            // 目标进制下拉框
            hComboTo = CreateWindowW(L"COMBOBOX", NULL,
                WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                145, 92, 70, 100, hwnd, NULL, GetModuleHandle(NULL), NULL);
            SendMessage(hComboTo, WM_SETFONT, (WPARAM)comboFont, 0);
            
            // 添加进制选项
            for (int i = 0; i < 4; i++) {
                SendMessageW(hComboFrom, CB_ADDSTRING, 0, (LPARAM)radixOptions[i]);
                SendMessageW(hComboTo, CB_ADDSTRING, 0, (LPARAM)radixOptions[i]);
            }
            
            // 设置默认值（十进制）
            SendMessage(hComboFrom, CB_SETCURSEL, 2, 0);
            SendMessage(hComboTo, CB_SETCURSEL, 0, 0);
            
            // 转换按钮（放在进制转换下方）
            hBtnConvert = CreateWindowW(L"BUTTON", L"进制转换",
                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                10, 125, WINDOW_WIDTH - 20, 28, hwnd, (HMENU)100, GetModuleHandle(NULL), NULL);
            HFONT btnFont = CreateFontW(14, 0, 0, 0, FW_BOLD, 0, 0, 0, 0, 0, 0, 0, 0, L"Arial");
            SendMessage(hBtnConvert, WM_SETFONT, (WPARAM)btnFont, 0);
            
            // 创建计算器按钮
            for (int row = 0; row < 7; row++) {
                for (int col = 0; col < 4; col++) {
                    if (btnLabels[row][col][0] == L'\0') continue;
                    
                    int btnX = START_X + col * (BTN_SIZE + GAP);
                    int btnY = START_Y + row * (BTN_SIZE + GAP);
                    int btnWidth = BTN_SIZE;
                    
                    if (wcscmp(btnLabels[row][col], L"0") == 0 || 
                        wcscmp(btnLabels[row][col], L"π") == 0) {
                        btnWidth = BTN_SIZE * 2 + GAP;
                    }
                    
                    HWND hBtn = CreateWindowW(
                        L"BUTTON",
                        btnLabels[row][col],
                        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                        btnX, btnY,
                        btnWidth, BTN_SIZE,
                        hwnd,
                        (HMENU)(row * 4 + col + 1),
                        GetModuleHandle(NULL),
                        NULL
                    );
                    HFONT calcBtnFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, 0, 0, 0, 0, 0, 0, 0, 0, L"Arial");
                    SendMessage(hBtn, WM_SETFONT, (WPARAM)calcBtnFont, 0);
                    buttons.push_back(hBtn);
                }
            }
            break;
        }
        
        case WM_COMMAND: {
            if (HIWORD(wParam) == BN_CLICKED) {
                int btnId = LOWORD(wParam);
                
                // 角度/弧度切换按钮
                if (btnId == 101) {
                    isDegreeMode = !isDegreeMode;
                    if (isDegreeMode) {
                        SetWindowTextW(hBtnDegRad, L"角度 (Deg)");
                    } else {
                        SetWindowTextW(hBtnDegRad, L"弧度 (Rad)");
                    }
                    break;
                }
                
                // 转换按钮
                if (btnId == 100) {
                    wchar_t buffer[256];
                    GetWindowTextW(hEdit, buffer, 256);
                    wstring currentExpr = buffer;
                    
                    if (!currentExpr.empty()) {
                        int fromIdx = SendMessage(hComboFrom, CB_GETCURSEL, 0, 0);
                        int toIdx = SendMessage(hComboTo, CB_GETCURSEL, 0, 0);
                        
                        if (fromIdx != CB_ERR && toIdx != CB_ERR) {
                            int fromRadix = radixValues[fromIdx];
                            int toRadix = radixValues[toIdx];
                            
                            long long decimalValue = parseToDecimal(currentExpr, fromRadix);
                            wstring result = fromDecimal(decimalValue, toRadix);
                            
                            SetWindowTextW(hEdit, result.c_str());
                            expression = result;
                        }
                    }
                    break;
                }
                
                // 计算器按钮
                int btnIndex = btnId - 1;
                int row = btnIndex / 4;
                int col = btnIndex % 4;
                
                if (row >= 0 && row < 7 && col >= 0 && col < 4) {
                    const wchar_t* btnText = btnLabels[row][col];
                    
                    if (wcscmp(btnText, L"C") == 0) {
                        expression = L"";
                        SetWindowTextW(hEdit, L"");
                    } else if (wcscmp(btnText, L"±") == 0) {
                        if (!expression.empty()) {
                            if (expression[0] == L'-') {
                                expression = expression.substr(1);
                            } else {
                                expression = L"-" + expression;
                            }
                            SetWindowTextW(hEdit, expression.c_str());
                        }
                    } else if (wcscmp(btnText, L"%") == 0) {
                        double val = evaluateExpression(expression);
                        val /= 100.0;
                        expression = formatNumber(val);
                        SetWindowTextW(hEdit, expression.c_str());
                    } else if (wcscmp(btnText, L"=") == 0) {
                        double result = evaluateExpression(expression);
                        expression = formatNumber(result);
                        SetWindowTextW(hEdit, expression.c_str());
                    } else if (wcscmp(btnText, L"π") == 0) {
                        expression += to_wstring(3.14159265358979323846);
                        SetWindowTextW(hEdit, expression.c_str());
                    } else if (wcscmp(btnText, L"√") == 0) {
                        double val = evaluateExpression(expression);
                        if (val < 0) {
                            SetWindowTextW(hEdit, L"错误");
                            expression = L"";
                        } else {
                            expression = formatNumber(sqrt(val));
                            SetWindowTextW(hEdit, expression.c_str());
                        }
                    } else if (wcscmp(btnText, L"sin") == 0) {
                        double val = evaluateExpression(expression);
                        if (isDegreeMode) {
                            val = val * 3.14159265358979323846 / 180.0; // 角度转弧度
                        }
                        expression = formatNumber(sin(val));
                        SetWindowTextW(hEdit, expression.c_str());
                    } else if (wcscmp(btnText, L"cos") == 0) {
                        double val = evaluateExpression(expression);
                        if (isDegreeMode) {
                            val = val * 3.14159265358979323846 / 180.0;
                        }
                        expression = formatNumber(cos(val));
                        SetWindowTextW(hEdit, expression.c_str());
                    } else if (wcscmp(btnText, L"tan") == 0) {
                        double val = evaluateExpression(expression);
                        if (isDegreeMode) {
                            val = val * 3.14159265358979323846 / 180.0;
                        }
                        expression = formatNumber(tan(val));
                        SetWindowTextW(hEdit, expression.c_str());
                    } else if (wcscmp(btnText, L"asin") == 0) {
                        double val = evaluateExpression(expression);
                        double result = asin(val);
                        if (isDegreeMode) {
                            result = result * 180.0 / 3.14159265358979323846; // 弧度转角度
                        }
                        expression = formatNumber(result);
                        SetWindowTextW(hEdit, expression.c_str());
                    } else if (wcscmp(btnText, L"acos") == 0) {
                        double val = evaluateExpression(expression);
                        double result = acos(val);
                        if (isDegreeMode) {
                            result = result * 180.0 / 3.14159265358979323846;
                        }
                        expression = formatNumber(result);
                        SetWindowTextW(hEdit, expression.c_str());
                    } else if (wcscmp(btnText, L"atan") == 0) {
                        double val = evaluateExpression(expression);
                        double result = atan(val);
                        if (isDegreeMode) {
                            result = result * 180.0 / 3.14159265358979323846;
                        }
                        expression = formatNumber(result);
                        SetWindowTextW(hEdit, expression.c_str());
                    } else {
                        expression += btnText;
                        SetWindowTextW(hEdit, expression.c_str());
                    }
                }
            }
            break;
        }
        
        case WM_CTLCOLORBTN: {
            HDC hdc = (HDC)wParam;
            SetBkColor(hdc, RGB(52, 73, 94));
            SetTextColor(hdc, RGB(255, 255, 255));
            return (LRESULT)CreateSolidBrush(RGB(52, 73, 94));
        }
        
        case WM_DESTROY: {
            PostQuitMessage(0);
            break;
        }
        
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// 程序入口
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"CalculatorClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    
    if (!RegisterClassW(&wc)) {
        MessageBoxW(NULL, L"窗口注册失败", L"错误", MB_ICONERROR);
        return 0;
    }
    
    HWND hwnd = CreateWindowExW(
        0,
        L"CalculatorClass",
        L"C++ 计算器 - 科学计算",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        WINDOW_WIDTH + 20, WINDOW_HEIGHT + 60,
        NULL,
        NULL,
        hInstance,
        NULL
    );
    
    if (!hwnd) {
        MessageBoxW(NULL, L"窗口创建失败", L"错误", MB_ICONERROR);
        return 0;
    }
    
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return 0;
}