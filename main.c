
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sqlite3.h>

#define BUTTON_LOGIN 1
#define BUTTON_REGISTER 2
#define BUTTON_EXIT 3
#define BUTTON_CREATE_ACCOUNT 12
#define BUTTON_LOGOUT 13

#define INPUT_ACCOUNT_ID 4
#define INPUT_PASSWORD 5

#define INPUT_FIRST_NAME 6
#define INPUT_MIDDLE_NAME 7
#define INPUT_LAST_NAME 8
#define INPUT_NIN_BVN 9
#define INPUT_PHONE_NUMBER 10
#define INPUT_NEW_PASSWORD 11

#define LIST_TRANSACTIONS 14

sqlite3 *db;

HWND register_window;
HWND dashboard_window;
HWND main_window;

sqlite3_int64 logged_in_user_id;
char logged_in_user_name[100];

/* DARK THEME BRUSHES */

HBRUSH dark_brush;
HBRUSH panel_brush;

/* COLOUR SETTINGS */

#define DARK_BACKGROUND RGB(16, 24, 39)
#define PANEL_BACKGROUND RGB(30, 41, 59)
#define WHITE_TEXT RGB(255, 255, 255)

#define CREDIT_GREEN RGB(22, 163, 74)
#define DEBIT_RED RGB(220, 38, 38)
#define RECHARGE_BLUE RGB(37, 99, 235)


/* DRAW DARK BUTTONS */

void DrawDarkButton(DRAWITEMSTRUCT *draw)
{
    HBRUSH button_brush = CreateSolidBrush(PANEL_BACKGROUND);

    FillRect(draw->hDC, &draw->rcItem, button_brush);

    DeleteObject(button_brush);

    SetBkMode(draw->hDC, TRANSPARENT);
    SetTextColor(draw->hDC, WHITE_TEXT);

    char button_text[100];

    GetWindowText(draw->hwndItem,
        button_text, sizeof(button_text));

    RECT text_rect = draw->rcItem;

    DrawTextA(draw->hDC, button_text, -1,
        &text_rect,
        DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    if (draw->itemState & ODS_FOCUS)
    {
        DrawFocusRect(draw->hDC, &draw->rcItem);
    }
}


/* LOAD USER TRANSACTIONS */

void LoadTransactions(HWND listbox)
{
    SendMessage(listbox, LB_RESETCONTENT, 0, 0);

    const char *sql =
        "SELECT id, amount, account_num, type, date "
        "FROM transact "
        "WHERE user_id = ? "
        "ORDER BY id DESC;";

    sqlite3_stmt *stmt = NULL;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) == SQLITE_OK)
    {
        sqlite3_bind_int64(stmt, 1, logged_in_user_id);

        int transaction_count = 0;

        while (sqlite3_step(stmt) == SQLITE_ROW)
        {
            int transaction_id = sqlite3_column_int(stmt, 0);
            int amount = sqlite3_column_int(stmt, 1);
            int type = sqlite3_column_int(stmt, 3);

            const unsigned char *account =
                sqlite3_column_text(stmt, 2);

            const unsigned char *date =
                sqlite3_column_text(stmt, 4);

            char account_number[50];
            char transaction_date[100];
            char transaction_type[30];
            char line[400];

            snprintf(account_number, sizeof(account_number),
                "%s", account ? (const char *)account : "");

            snprintf(transaction_date, sizeof(transaction_date),
                "%s", date ? (const char *)date : "");

            transaction_date[strcspn(transaction_date, "\r\n")] = '\0';

            if (type == 0)
            {
                strcpy(transaction_type, "CREDIT");
            }
            else if (type == 1)
            {
                strcpy(transaction_type, "DEBIT");
            }
            else if (type == 2)
            {
                strcpy(transaction_type, "RECHARGE CARD");
            }
            else
            {
                strcpy(transaction_type, "UNKNOWN");
            }

            snprintf(line, sizeof(line),
                "ID: %d   |   %s   |   Amount: %d   |   Account: %s   |   Date: %s",
                transaction_id,
                transaction_type,
                amount,
                account_number,
                transaction_date);

            LRESULT index = SendMessage(listbox,
                LB_ADDSTRING, 0, (LPARAM)line);

            if (index != LB_ERR && index != LB_ERRSPACE)
            {
                SendMessage(listbox, LB_SETITEMDATA,
                    index, (LPARAM)type);
            }

            transaction_count++;
        }

        sqlite3_finalize(stmt);

        if (transaction_count == 0)
        {
            LRESULT index = SendMessage(listbox,
                LB_ADDSTRING, 0, (LPARAM)"No transactions yet.");

            if (index != LB_ERR && index != LB_ERRSPACE)
            {
                SendMessage(listbox, LB_SETITEMDATA,
                    index, (LPARAM)-1);
            }
        }
    }
    else
    {
        char error_message[300];

        snprintf(error_message, sizeof(error_message),
            "Could not load transactions: %s", sqlite3_errmsg(db));

        LRESULT index = SendMessage(listbox,
            LB_ADDSTRING, 0, (LPARAM)error_message);

        if (index != LB_ERR && index != LB_ERRSPACE)
        {
            SendMessage(listbox, LB_SETITEMDATA,
                index, (LPARAM)-1);
        }
    }
}


/* DASHBOARD WINDOW */

LRESULT CALLBACK DashboardWndProc(HWND hwnd, UINT msg,
                                  WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            char welcome_message[150];
            char account_message[100];

            snprintf(welcome_message, sizeof(welcome_message),
                "Welcome, %s!", logged_in_user_name);

            snprintf(account_message, sizeof(account_message),
                "Account ID: %lld", (long long)logged_in_user_id);

            CreateWindow("STATIC", "ANDERSONBANK",
                WS_VISIBLE | WS_CHILD,
                40, 30, 300, 40,
                hwnd, NULL, NULL, NULL);

            CreateWindow("STATIC", welcome_message,
                WS_VISIBLE | WS_CHILD,
                40, 100, 400, 30,
                hwnd, NULL, NULL, NULL);

            CreateWindow("STATIC", account_message,
                WS_VISIBLE | WS_CHILD,
                40, 145, 300, 30,
                hwnd, NULL, NULL, NULL);

            CreateWindow("STATIC", "TRANSACTION HISTORY",
                WS_VISIBLE | WS_CHILD,
                40, 195, 300, 30,
                hwnd, NULL, NULL, NULL);

            CreateWindow("STATIC",
                "Credit: Green     Debit: Red     Recharge Card: Blue",
                WS_VISIBLE | WS_CHILD,
                40, 225, 600, 25,
                hwnd, NULL, NULL, NULL);

            HWND transaction_list = CreateWindowEx(
                WS_EX_CLIENTEDGE,
                "LISTBOX",
                NULL,
                WS_VISIBLE | WS_CHILD | WS_VSCROLL |
                LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS,
                40, 260, 740, 270,
                hwnd,
                (HMENU)LIST_TRANSACTIONS,
                (HINSTANCE)GetWindowLongPtr(hwnd, GWLP_HINSTANCE),
                NULL
            );

            if (transaction_list != NULL)
            {
                LoadTransactions(transaction_list);
            }

            CreateWindow("BUTTON", "Logout",
                WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
                40, 550, 120, 40,
                hwnd, (HMENU)BUTTON_LOGOUT, NULL, NULL);

            return 0;
        }

        /* DARK BACKGROUND AND TEXT */

        case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;

            SetTextColor(hdc, WHITE_TEXT);
            SetBkMode(hdc, TRANSPARENT);

            return (LRESULT)dark_brush;
        }

        case WM_CTLCOLOREDIT:
        {
            HDC hdc = (HDC)wParam;

            SetTextColor(hdc, WHITE_TEXT);
            SetBkColor(hdc, PANEL_BACKGROUND);

            return (LRESULT)panel_brush;
        }

        case WM_MEASUREITEM:
        {
            MEASUREITEMSTRUCT *measure =
                (MEASUREITEMSTRUCT *)lParam;

            if (measure->CtlID == LIST_TRANSACTIONS)
            {
                measure->itemHeight = 30;
                return TRUE;
            }

            break;
        }

        case WM_DRAWITEM:
        {
            DRAWITEMSTRUCT *draw =
                (DRAWITEMSTRUCT *)lParam;

            if (draw->CtlID == LIST_TRANSACTIONS)
            {
                if (draw->itemID == (UINT)-1)
                {
                    return TRUE;
                }

                char text[500] = "";

                SendMessage(draw->hwndItem,
                    LB_GETTEXT,
                    draw->itemID,
                    (LPARAM)text);

                int type = (int)SendMessage(draw->hwndItem,
                    LB_GETITEMDATA,
                    draw->itemID,
                    0);

                COLORREF text_color = WHITE_TEXT;

                if (type == 0)
                {
                    text_color = CREDIT_GREEN;
                }
                else if (type == 1)
                {
                    text_color = DEBIT_RED;
                }
                else if (type == 2)
                {
                    text_color = RECHARGE_BLUE;
                }

                if (draw->itemState & ODS_SELECTED)
                {
                    FillRect(draw->hDC, &draw->rcItem,
                        GetSysColorBrush(COLOR_HIGHLIGHT));

                    SetTextColor(draw->hDC,
                        GetSysColor(COLOR_HIGHLIGHTTEXT));
                }
                else
                {
                    FillRect(draw->hDC, &draw->rcItem,
                        panel_brush);

                    SetTextColor(draw->hDC, text_color);
                }

                SetBkMode(draw->hDC, TRANSPARENT);

                RECT text_rect = draw->rcItem;
                text_rect.left += 8;

                DrawTextA(draw->hDC, text, -1,
                    &text_rect,
                    DT_LEFT | DT_VCENTER |
                    DT_SINGLELINE | DT_END_ELLIPSIS);

                return TRUE;
            }

            if (draw->CtlType == ODT_BUTTON)
            {
                DrawDarkButton(draw);
                return TRUE;
            }

            break;
        }

        case WM_COMMAND:
        {
            if (LOWORD(wParam) == BUTTON_LOGOUT)
            {
                DestroyWindow(hwnd);
                return 0;
            }

            break;
        }

        case WM_DESTROY:
        {
            dashboard_window = NULL;

            if (main_window != NULL)
            {
                ShowWindow(main_window, SW_SHOW);
                SetForegroundWindow(main_window);
            }

            return 0;
        }
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}


/* REGISTRATION WINDOW */

LRESULT CALLBACK RegisterWndProc(HWND hwnd, UINT msg,
                                 WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            CreateWindow("STATIC", "First Name:",
                WS_VISIBLE | WS_CHILD,
                30, 30, 120, 25,
                hwnd, NULL, NULL, NULL);

            CreateWindow("EDIT", "",
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                160, 30, 200, 25,
                hwnd, (HMENU)INPUT_FIRST_NAME, NULL, NULL);

            CreateWindow("STATIC", "Middle Name:",
                WS_VISIBLE | WS_CHILD,
                30, 75, 120, 25,
                hwnd, NULL, NULL, NULL);

            CreateWindow("EDIT", "",
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                160, 75, 200, 25,
                hwnd, (HMENU)INPUT_MIDDLE_NAME, NULL, NULL);

            CreateWindow("STATIC", "Last Name:",
                WS_VISIBLE | WS_CHILD,
                30, 120, 120, 25,
                hwnd, NULL, NULL, NULL);

            CreateWindow("EDIT", "",
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                160, 120, 200, 25,
                hwnd, (HMENU)INPUT_LAST_NAME, NULL, NULL);

            CreateWindow("STATIC", "NIN/BVN:",
                WS_VISIBLE | WS_CHILD,
                30, 165, 120, 25,
                hwnd, NULL, NULL, NULL);

            CreateWindow("EDIT", "",
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                160, 165, 200, 25,
                hwnd, (HMENU)INPUT_NIN_BVN, NULL, NULL);

            CreateWindow("STATIC", "Phone Number:",
                WS_VISIBLE | WS_CHILD,
                30, 210, 120, 25,
                hwnd, NULL, NULL, NULL);

            CreateWindow("EDIT", "",
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                160, 210, 200, 25,
                hwnd, (HMENU)INPUT_PHONE_NUMBER, NULL, NULL);

            CreateWindow("STATIC", "Password:",
                WS_VISIBLE | WS_CHILD,
                30, 255, 120, 25,
                hwnd, NULL, NULL, NULL);

            CreateWindow("EDIT", "",
                WS_VISIBLE | WS_CHILD | WS_BORDER | ES_PASSWORD,
                160, 255, 200, 25,
                hwnd, (HMENU)INPUT_NEW_PASSWORD, NULL, NULL);

            CreateWindow("BUTTON", "Create Account",
                WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
                160, 300, 200, 35,
                hwnd, (HMENU)BUTTON_CREATE_ACCOUNT, NULL, NULL);

            return 0;
        }

        case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;

            SetTextColor(hdc, WHITE_TEXT);
            SetBkMode(hdc, TRANSPARENT);

            return (LRESULT)dark_brush;
        }

        case WM_CTLCOLOREDIT:
        {
            HDC hdc = (HDC)wParam;

            SetTextColor(hdc, WHITE_TEXT);
            SetBkColor(hdc, PANEL_BACKGROUND);

            return (LRESULT)panel_brush;
        }

        case WM_DRAWITEM:
        {
            DRAWITEMSTRUCT *draw =
                (DRAWITEMSTRUCT *)lParam;

            if (draw->CtlType == ODT_BUTTON)
            {
                DrawDarkButton(draw);
                return TRUE;
            }

            break;
        }

        case WM_COMMAND:
        {
            switch (LOWORD(wParam))
            {
                case BUTTON_CREATE_ACCOUNT:
                {
                    char first_name[50];
                    char middle_name[50];
                    char last_name[50];
                    char nin_bvn[30];
                    char phone_number[20];
                    char password[50];

                    GetWindowText(GetDlgItem(hwnd, INPUT_FIRST_NAME),
                        first_name, sizeof(first_name));

                    GetWindowText(GetDlgItem(hwnd, INPUT_MIDDLE_NAME),
                        middle_name, sizeof(middle_name));

                    GetWindowText(GetDlgItem(hwnd, INPUT_LAST_NAME),
                        last_name, sizeof(last_name));

                    GetWindowText(GetDlgItem(hwnd, INPUT_NIN_BVN),
                        nin_bvn, sizeof(nin_bvn));

                    GetWindowText(GetDlgItem(hwnd, INPUT_PHONE_NUMBER),
                        phone_number, sizeof(phone_number));

                    GetWindowText(GetDlgItem(hwnd, INPUT_NEW_PASSWORD),
                        password, sizeof(password));

                    if (strlen(first_name) == 0)
                    {
                        MessageBox(hwnd, "Please enter your First Name!",
                            "AndersonBank", MB_OK | MB_ICONWARNING);
                    }
                    else if (strlen(last_name) == 0)
                    {
                        MessageBox(hwnd, "Please enter your Last Name!",
                            "AndersonBank", MB_OK | MB_ICONWARNING);
                    }
                    else if (strlen(nin_bvn) == 0)
                    {
                        MessageBox(hwnd, "Please enter your NIN/BVN!",
                            "AndersonBank", MB_OK | MB_ICONWARNING);
                    }
                    else if (strlen(phone_number) == 0)
                    {
                        MessageBox(hwnd, "Please enter your Phone Number!",
                            "AndersonBank", MB_OK | MB_ICONWARNING);
                    }
                    else if (strlen(password) == 0)
                    {
                        MessageBox(hwnd, "Please enter your Password!",
                            "AndersonBank", MB_OK | MB_ICONWARNING);
                    }
                    else
                    {
                        const char *sql =
                            "INSERT INTO users "
                            "(first_name, middle_name, last_name, "
                            "nin_bvn, phone_number, password) "
                            "VALUES (?, ?, ?, ?, ?, ?);";

                        sqlite3_stmt *stmt = NULL;

                        if (sqlite3_prepare_v2(db, sql, -1,
                            &stmt, NULL) == SQLITE_OK)
                        {
                            sqlite3_bind_text(stmt, 1, first_name,
                                -1, SQLITE_TRANSIENT);

                            sqlite3_bind_text(stmt, 2, middle_name,
                                -1, SQLITE_TRANSIENT);

                            sqlite3_bind_text(stmt, 3, last_name,
                                -1, SQLITE_TRANSIENT);

                            sqlite3_bind_text(stmt, 4, nin_bvn,
                                -1, SQLITE_TRANSIENT);

                            sqlite3_bind_text(stmt, 5, phone_number,
                                -1, SQLITE_TRANSIENT);

                            sqlite3_bind_text(stmt, 6, password,
                                -1, SQLITE_TRANSIENT);

                            if (sqlite3_step(stmt) == SQLITE_DONE)
                            {
                                sqlite3_int64 new_id =
                                    sqlite3_last_insert_rowid(db);

                                char message[120];

                                snprintf(message, sizeof(message),
                                    "Account created successfully!\n"
                                    "Your Account ID is: %lld",
                                    (long long)new_id);

                                sqlite3_finalize(stmt);

                                MessageBox(hwnd, message,
                                    "Registration Successful",
                                    MB_OK | MB_ICONINFORMATION);

                                DestroyWindow(hwnd);
                            }
                            else
                            {
                                MessageBox(hwnd, sqlite3_errmsg(db),
                                    "Database Error",
                                    MB_OK | MB_ICONERROR);

                                sqlite3_finalize(stmt);
                            }
                        }
                        else
                        {
                            MessageBox(hwnd, sqlite3_errmsg(db),
                                "Database Error", MB_OK | MB_ICONERROR);
                        }
                    }

                    return 0;
                }
            }

            break;
        }

        case WM_DESTROY:
            register_window = NULL;
            return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}


/* MAIN LOGIN WINDOW */

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg,
                         WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;

            SetTextColor(hdc, WHITE_TEXT);
            SetBkMode(hdc, TRANSPARENT);

            return (LRESULT)dark_brush;
        }

        case WM_CTLCOLOREDIT:
        {
            HDC hdc = (HDC)wParam;

            SetTextColor(hdc, WHITE_TEXT);
            SetBkColor(hdc, PANEL_BACKGROUND);

            return (LRESULT)panel_brush;
        }

        case WM_DRAWITEM:
        {
            DRAWITEMSTRUCT *draw =
                (DRAWITEMSTRUCT *)lParam;

            if (draw->CtlType == ODT_BUTTON)
            {
                DrawDarkButton(draw);
                return TRUE;
            }

            break;
        }

        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case BUTTON_LOGIN:
                {
                    char account_id[20];
                    char password[30];

                    GetWindowText(GetDlgItem(hwnd, INPUT_ACCOUNT_ID),
                        account_id, sizeof(account_id));

                    GetWindowText(GetDlgItem(hwnd, INPUT_PASSWORD),
                        password, sizeof(password));

                    if (strlen(account_id) == 0)
                    {
                        MessageBox(hwnd, "Please enter your Account ID!",
                            "AndersonBank", MB_OK | MB_ICONWARNING);
                    }
                    else if (strlen(password) == 0)
                    {
                        MessageBox(hwnd, "Please enter your Password!",
                            "AndersonBank", MB_OK | MB_ICONWARNING);
                    }
                    else
                    {
                        char *endptr;
                        long id = strtol(account_id, &endptr, 10);

                        if (*endptr != '\0' || id <= 0 ||
                            id > 2147483647)
                        {
                            MessageBox(hwnd, "Invalid Account ID!",
                                "AndersonBank", MB_OK | MB_ICONERROR);
                            break;
                        }

                        const char *sql =
                            "SELECT id, first_name, last_name FROM users "
                            "WHERE id = ? AND password = ?;";

                        sqlite3_stmt *stmt = NULL;

                        if (sqlite3_prepare_v2(db, sql, -1,
                            &stmt, NULL) == SQLITE_OK)
                        {
                            sqlite3_bind_int(stmt, 1, (int)id);

                            sqlite3_bind_text(stmt, 2, password,
                                -1, SQLITE_TRANSIENT);

                            if (sqlite3_step(stmt) == SQLITE_ROW)
                            {
                                logged_in_user_id =
                                    sqlite3_column_int64(stmt, 0);

                                const unsigned char *first =
                                    sqlite3_column_text(stmt, 1);

                                const unsigned char *last =
                                    sqlite3_column_text(stmt, 2);

                                snprintf(logged_in_user_name,
                                    sizeof(logged_in_user_name),
                                    "%s %s",
                                    first ? (const char *)first : "",
                                    last ? (const char *)last : "");

                                sqlite3_finalize(stmt);

                                dashboard_window = CreateWindow(
                                    "AndersonBankDashboard",
                                    "AndersonBank Dashboard",
                                    WS_OVERLAPPEDWINDOW,
                                    CW_USEDEFAULT,
                                    CW_USEDEFAULT,
                                    850,
                                    650,
                                    NULL,
                                    NULL,
                                    (HINSTANCE)GetWindowLongPtr(
                                        hwnd, GWLP_HINSTANCE),
                                    NULL
                                );

                                if (dashboard_window != NULL)
                                {
                                    ShowWindow(dashboard_window, SW_SHOW);
                                    UpdateWindow(dashboard_window);
                                    ShowWindow(hwnd, SW_HIDE);
                                }
                                else
                                {
                                    MessageBox(hwnd,
                                        "Could not open the dashboard!",
                                        "AndersonBank",
                                        MB_OK | MB_ICONERROR);
                                }
                            }
                            else
                            {
                                MessageBox(hwnd,
                                    "Invalid Account ID or Password!",
                                    "AndersonBank",
                                    MB_OK | MB_ICONERROR);

                                sqlite3_finalize(stmt);
                            }
                        }
                        else
                        {
                            MessageBox(hwnd, sqlite3_errmsg(db),
                                "Database Error", MB_OK | MB_ICONERROR);
                        }
                    }

                    break;
                }

                case BUTTON_REGISTER:
                {
                    if (register_window == NULL)
                    {
                        register_window = CreateWindow(
                            "AndersonBankRegister",
                            "AndersonBank - Registration",
                            WS_OVERLAPPEDWINDOW,
                            CW_USEDEFAULT,
                            CW_USEDEFAULT,
                            430,
                            390,
                            hwnd,
                            NULL,
                            (HINSTANCE)GetWindowLongPtr(
                                hwnd, GWLP_HINSTANCE),
                            NULL
                        );
                    }

                    if (register_window != NULL)
                    {
                        ShowWindow(register_window, SW_SHOW);
                        SetForegroundWindow(register_window);
                    }

                    break;
                }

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


/* PROGRAM START */

int WINAPI WinMain(HINSTANCE hInstance,
                   HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine,
                   int nCmdShow)
{
    if (sqlite3_open("bank.db", &db) != SQLITE_OK)
    {
        MessageBox(NULL, "Database connection failed!",
            "AndersonBank", MB_OK | MB_ICONERROR);

        sqlite3_close(db);
        return 1;
    }

    /* CREATE DARK THEME BRUSHES */

    dark_brush = CreateSolidBrush(DARK_BACKGROUND);
    panel_brush = CreateSolidBrush(PANEL_BACKGROUND);

    WNDCLASS wc = {0};

    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "AndersonBankWindow";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = dark_brush;

    RegisterClass(&wc);


    WNDCLASS register_wc = {0};

    register_wc.lpfnWndProc = RegisterWndProc;
    register_wc.hInstance = hInstance;
    register_wc.lpszClassName = "AndersonBankRegister";
    register_wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    register_wc.hbrBackground = dark_brush;

    RegisterClass(&register_wc);


    WNDCLASS dashboard_wc = {0};

    dashboard_wc.lpfnWndProc = DashboardWndProc;
    dashboard_wc.hInstance = hInstance;
    dashboard_wc.lpszClassName = "AndersonBankDashboard";
    dashboard_wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    dashboard_wc.hbrBackground = dark_brush;

    RegisterClass(&dashboard_wc);


    main_window = CreateWindow(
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

    if (main_window == NULL)
    {
        DeleteObject(dark_brush);
        DeleteObject(panel_brush);
        sqlite3_close(db);
        return 1;
    }

    CreateWindow("STATIC", "Account ID:",
        WS_VISIBLE | WS_CHILD,
        50, 50, 100, 25,
        main_window, NULL, hInstance, NULL);

    CreateWindow("EDIT", "",
        WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
        150, 50, 200, 25,
        main_window, (HMENU)INPUT_ACCOUNT_ID, hInstance, NULL);

    CreateWindow("STATIC", "Password:",
        WS_VISIBLE | WS_CHILD,
        50, 100, 100, 25,
        main_window, NULL, hInstance, NULL);

    CreateWindow("EDIT", "",
        WS_VISIBLE | WS_CHILD | WS_BORDER | ES_PASSWORD,
        150, 100, 200, 25,
        main_window, (HMENU)INPUT_PASSWORD, hInstance, NULL);

    CreateWindow("BUTTON", "Login",
        WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
        150, 150, 100, 35,
        main_window, (HMENU)BUTTON_LOGIN, hInstance, NULL);

    CreateWindow("BUTTON", "Register",
        WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
        270, 150, 100, 35,
        main_window, (HMENU)BUTTON_REGISTER, hInstance, NULL);

    CreateWindow("BUTTON", "Exit",
        WS_VISIBLE | WS_CHILD | BS_OWNERDRAW,
        390, 150, 100, 35,
        main_window, (HMENU)BUTTON_EXIT, hInstance, NULL);


    ShowWindow(main_window, nCmdShow);
    UpdateWindow(main_window);

    MSG msg;

    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    /* RELEASE THE BRUSHES */

    DeleteObject(dark_brush);
    DeleteObject(panel_brush);

    sqlite3_close(db);

    return 0;
}
