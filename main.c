
#include <windows.h>

#define BUTTON_LOGIN 1
#define BUTTON_REGISTER 2
#define BUTTON_EXIT 3

// Window procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_COMMAND:

            switch (LOWORD(wParam))
            {
                case BUTTON_LOGIN:
                    MessageBox(hwnd, "Login clicked!",
                               "AndersonBank", MB_OK);
                    break;

                case BUTTON_REGISTER:
                    MessageBox(hwnd, "Register clicked!",
                               "AndersonBank", MB_OK);
                    break;

                case BUTTON_EXIT:
                    DestroyWindow(hwnd);
                    break;
            }

            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance,
                   HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine,
                   int nCmdShow)
{
    WNDCLASS wc = {0};

    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "AndersonBankWindow";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClass(&wc);

    HWND hwnd = CreateWindow(
        "AndersonBankWindow",
        "AndersonBank",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        800,
        600,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (hwnd == NULL)
        return 1;

    // Login button
    CreateWindow(
        "BUTTON",
        "Login",
        WS_VISIBLE | WS_CHILD,
        50, 50, 120, 40,
        hwnd,
        (HMENU)BUTTON_LOGIN,
        hInstance,
        NULL
    );

    // Register button
    CreateWindow(
        "BUTTON",
        "Register",
        WS_VISIBLE | WS_CHILD,
        50, 110, 120, 40,
        hwnd,
        (HMENU)BUTTON_REGISTER,
        hInstance,
        NULL
    );

    // Exit button
    CreateWindow(
        "BUTTON",
        "Exit",
        WS_VISIBLE | WS_CHILD,
        50, 170, 120, 40,
        hwnd,
        (HMENU)BUTTON_EXIT,
        hInstance,
        NULL
    );

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;

    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
