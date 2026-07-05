#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef NT_SUCCESS
#define NT_SUCCESS(Status) (((NTSTATUS)(Status)) >= 0)
#endif

// Controls and Window IDs
#define ID_ADD      101
#define ID_VIEW     102
#define ID_VERIFY   103
#define ID_EXIT     104

#define ID_EVID     201
#define ID_FNAME    202
#define ID_FPATH    203
#define ID_INVEST   204
#define ID_CASE     205
#define ID_STATUS   206
#define ID_BROWSE   208
#define ID_LISTVIEW 209
#define ID_CLEAR    210

// Evidence Struct (maintaining binary format alignment)
struct Evidence
{
    int evidenceID;
    char fileName[100];
    char filePath[200];
    long fileSize;
    char investigator[100];
    char caseID[50];
    char status[30];
    char hash[100];
};

// Global handles
HWND hEvidenceID;
HWND hFileName;
HWND hFilePath;
HWND hInvestigator;
HWND hCaseID;
HWND hStatus;
HWND hListView;
HFONT hNormalFont = NULL;

// Function Prototypes
LRESULT CALLBACK WindowProcedure(HWND, UINT, WPARAM, LPARAM);
void sanitizePath(const char *inputPath, char *outputPath, size_t maxLen);
BOOL fileExists(const char *path);
long getFileSize(const char *path);
BOOL calculateSHA256(const char *path, char *outputHash, DWORD hashLen);
void saveEvidence(HWND hwnd);
void viewEvidence(HWND hwnd); // Keep original naming, but updates list
void verifyEvidence(HWND hwnd);
void loadEvidenceList(HWND hwndLV);
void initListViewColumns(HWND hwndLV);
void populateFieldsFromSelection(int itemIndex);
void clearFields();
void SetThemeFont(HWND hwndParent);
BOOL CALLBACK SetFontProc(HWND hwndChild, LPARAM lParam);

// WinMain entry point
int WINAPI WinMain(HINSTANCE hInst,
                   HINSTANCE hPrevInst,
                   LPSTR args,
                   int ncmdshow)
{
    // Initialize Common Controls (Visual Styles / ListView)
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&icex);

    WNDCLASS wc = {0};
    wc.hInstance = hInst;
    wc.lpszClassName = "EvidenceTracker";
    wc.lpfnWndProc = WindowProcedure;
    wc.hbrBackground = (HBRUSH)(COLOR_3DFACE+1);

    RegisterClass(&wc);

    // Calculate window size for exactly 1200x630 client area
    RECT rc = {0, 0, 1200, 630};
    AdjustWindowRect(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    int winWidth = rc.right - rc.left;
    int winHeight = rc.bottom - rc.top;

    HWND hwnd = CreateWindow(
        "EvidenceTracker",
        "Digital Evidence Tracker",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT,
        winWidth, winHeight,
        NULL,
        NULL,
        hInst,
        NULL);

    if (hwnd == NULL) {
        MessageBox(NULL, "Window Creation Failed!", "Fatal Error", MB_ICONERROR | MB_OK);
        return 0;
    }

    ShowWindow(hwnd, ncmdshow);
    UpdateWindow(hwnd);

    MSG msg;
    while(GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return msg.wParam;
}

// Window Procedure
LRESULT CALLBACK WindowProcedure(HWND hwnd,
                                 UINT msg,
                                 WPARAM wp,
                                 LPARAM lp)
{
    switch(msg)
    {
    case WM_CREATE:
    {
        // 1. Evidence Details Group Box
        CreateWindow("BUTTON", "Evidence Details",
                     WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                     20, 20, 360, 400,
                     hwnd, NULL, NULL, NULL);

        // 2. Labels and Inputs inside Evidence Details Group Box
        CreateWindow("STATIC", "Evidence ID:",
                     WS_VISIBLE | WS_CHILD,
                     40, 50, 100, 20,
                     hwnd, NULL, NULL, NULL);
        hEvidenceID = CreateWindow("EDIT", "",
                                   WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER,
                                   150, 50, 210, 23,
                                   hwnd, (HMENU)ID_EVID, NULL, NULL);
        SendMessage(hEvidenceID, EM_SETLIMITTEXT, 9, 0); // Safe limit (integer fits in 9 digits)

        CreateWindow("STATIC", "File Path:",
                     WS_VISIBLE | WS_CHILD,
                     40, 90, 100, 20,
                     hwnd, NULL, NULL, NULL);
        hFilePath = CreateWindow("EDIT", "",
                                 WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                                 150, 90, 140, 23,
                                 hwnd, (HMENU)ID_FPATH, NULL, NULL);
        SendMessage(hFilePath, EM_SETLIMITTEXT, 199, 0); // Matches e.filePath limit (200 - 1)

        CreateWindow("BUTTON", "Browse...",
                     WS_VISIBLE | WS_CHILD,
                     295, 90, 65, 23,
                     hwnd, (HMENU)ID_BROWSE, NULL, NULL);

        CreateWindow("STATIC", "File Name:",
                     WS_VISIBLE | WS_CHILD,
                     40, 130, 100, 20,
                     hwnd, NULL, NULL, NULL);
        hFileName = CreateWindow("EDIT", "",
                                 WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                                 150, 130, 210, 23,
                                 hwnd, (HMENU)ID_FNAME, NULL, NULL);
        SendMessage(hFileName, EM_SETLIMITTEXT, 99, 0); // Matches e.fileName limit (100 - 1)

        CreateWindow("STATIC", "Investigator:",
                     WS_VISIBLE | WS_CHILD,
                     40, 170, 100, 20,
                     hwnd, NULL, NULL, NULL);
        hInvestigator = CreateWindow("EDIT", "",
                                     WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                                     150, 170, 210, 23,
                                     hwnd, (HMENU)ID_INVEST, NULL, NULL);
        SendMessage(hInvestigator, EM_SETLIMITTEXT, 99, 0); // Matches e.investigator limit (100 - 1)

        CreateWindow("STATIC", "Case ID:",
                     WS_VISIBLE | WS_CHILD,
                     40, 210, 100, 20,
                     hwnd, NULL, NULL, NULL);
        hCaseID = CreateWindow("EDIT", "",
                               WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                               150, 210, 210, 23,
                               hwnd, (HMENU)ID_CASE, NULL, NULL);
        SendMessage(hCaseID, EM_SETLIMITTEXT, 49, 0); // Matches e.caseID limit (50 - 1)

        CreateWindow("STATIC", "Status:",
                     WS_VISIBLE | WS_CHILD,
                     40, 250, 100, 20,
                     hwnd, NULL, NULL, NULL);
        hStatus = CreateWindow("EDIT", "",
                               WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                               150, 250, 210, 23,
                               hwnd, (HMENU)ID_STATUS, NULL, NULL);
        SendMessage(hStatus, EM_SETLIMITTEXT, 29, 0); // Matches e.status limit (30 - 1)

        // 3. Actions Group Box
        CreateWindow("BUTTON", "Actions",
                     WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                     20, 430, 360, 160,
                     hwnd, NULL, NULL, NULL);

        CreateWindow("BUTTON", "Add Evidence",
                     WS_VISIBLE | WS_CHILD,
                     35, 460, 100, 35,
                     hwnd, (HMENU)ID_ADD, NULL, NULL);

        CreateWindow("BUTTON", "Verify Evidence",
                     WS_VISIBLE | WS_CHILD,
                     150, 460, 100, 35,
                     hwnd, (HMENU)ID_VERIFY, NULL, NULL);

        CreateWindow("BUTTON", "Refresh List",
                     WS_VISIBLE | WS_CHILD,
                     265, 460, 100, 35,
                     hwnd, (HMENU)ID_VIEW, NULL, NULL);

        CreateWindow("BUTTON", "Clear Fields",
                     WS_VISIBLE | WS_CHILD,
                     35, 510, 150, 35,
                     hwnd, (HMENU)ID_CLEAR, NULL, NULL);

        CreateWindow("BUTTON", "Exit",
                     WS_VISIBLE | WS_CHILD,
                     210, 510, 150, 35,
                     hwnd, (HMENU)ID_EXIT, NULL, NULL);

        // 4. Tracked Records Group Box
        CreateWindow("BUTTON", "Tracked Evidence Records",
                     WS_VISIBLE | WS_CHILD | BS_GROUPBOX,
                     400, 20, 770, 570,
                     hwnd, NULL, NULL, NULL);

        // 5. ListView Creation
        hListView = CreateWindow(WC_LISTVIEW, "",
                                 WS_VISIBLE | WS_CHILD | WS_BORDER | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                 415, 50, 740, 520,
                                 hwnd, (HMENU)ID_LISTVIEW, NULL, NULL);

        // Styling for ListView: Full row select, Gridlines, and Double Buffering (prevents flicker)
        ListView_SetExtendedListViewStyle(hListView, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);

        initListViewColumns(hListView);
        loadEvidenceList(hListView);

        // Apply theme font recursively to all children
        SetThemeFont(hwnd);
    }
    break;

    case WM_COMMAND:
    {
        switch(LOWORD(wp))
        {
        case ID_ADD:
            saveEvidence(hwnd);
            break;

        case ID_VIEW:
            loadEvidenceList(hListView);
            MessageBox(hwnd, "Evidence database list refreshed.", "Info", MB_OK | MB_ICONINFORMATION);
            break;

        case ID_VERIFY:
            verifyEvidence(hwnd);
            break;

        case ID_CLEAR:
            clearFields();
            break;

        case ID_EXIT:
            PostQuitMessage(0);
            break;

        case ID_BROWSE:
        {
            OPENFILENAME ofn;
            char szFile[MAX_PATH] = "";
            ZeroMemory(&ofn, sizeof(ofn));
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hwnd;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = sizeof(szFile);
            ofn.lpstrFilter = "All Files (*.*)\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.lpstrFileTitle = NULL;
            ofn.nMaxFileTitle = 0;
            ofn.lpstrInitialDir = NULL;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

            if (GetOpenFileName(&ofn))
            {
                SetWindowText(hFilePath, szFile);

                // Extract file name
                const char *pFileName = strrchr(szFile, '\\');
                if (!pFileName) pFileName = strrchr(szFile, '/');
                if (pFileName) pFileName++;
                else pFileName = szFile;

                SetWindowText(hFileName, pFileName);
            }
        }
        break;
        }
    }
    break;

    case WM_NOTIFY:
    {
        LPNMHDR lpnmhdr = (LPNMHDR)lp;
        if (lpnmhdr->idFrom == ID_LISTVIEW && lpnmhdr->code == LVN_ITEMCHANGED)
        {
            LPNMLISTVIEW pnmv = (LPNMLISTVIEW)lp;
            if ((pnmv->uChanged & LVIF_STATE) && (pnmv->uNewState & LVIS_SELECTED))
            {
                populateFieldsFromSelection(pnmv->iItem);
            }
        }
    }
    break;

    case WM_DESTROY:
        if (hNormalFont) {
            DeleteObject(hNormalFont);
        }
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wp, lp);
    }

    return 0;
}

// Path Sanitization Helper
void sanitizePath(const char *inputPath, char *outputPath, size_t maxLen)
{
    if (!inputPath || !outputPath || maxLen == 0) return;

    // Skip leading spaces
    const char *start = inputPath;
    while (*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') {
        start++;
    }

    // Skip starting double quotes
    BOOL hasStartQuote = FALSE;
    if (*start == '"') {
        start++;
        hasStartQuote = TRUE;
    }

    // Copy to output
    size_t i = 0;
    while (start[i] != '\0' && i < maxLen - 1) {
        outputPath[i] = start[i];
        i++;
    }
    outputPath[i] = '\0';

    // Trim trailing spaces and trailing double quotes
    int len = (int)strlen(outputPath);
    while (len > 0) {
        char last = outputPath[len - 1];
        if (last == ' ' || last == '\t' || last == '\r' || last == '\n') {
            outputPath[len - 1] = '\0';
            len--;
        } else if (last == '"' && hasStartQuote) {
            outputPath[len - 1] = '\0';
            len--;
            hasStartQuote = FALSE;
        } else if (last == '"') {
            outputPath[len - 1] = '\0';
            len--;
        } else {
            break;
        }
    }
}

// File existence checking
BOOL fileExists(const char *path)
{
    DWORD dwAttrib = GetFileAttributes(path);
    return (dwAttrib != INVALID_FILE_ATTRIBUTES && !(dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
}

// File size checking
long getFileSize(const char *path)
{
    HANDLE hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        return -1;
    }
    LARGE_INTEGER liSize;
    if (!GetFileSizeEx(hFile, &liSize)) {
        CloseHandle(hFile);
        return -1;
    }
    CloseHandle(hFile);
    return (long)liSize.QuadPart;
}

// Secure BCrypt SHA-256 Hashing
BOOL calculateSHA256(const char *path, char *outputHash, DWORD hashLen)
{
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_HASH_HANDLE hHash = NULL;
    NTSTATUS status = 0;
    HANDLE hFile = INVALID_HANDLE_VALUE;
    BYTE hashBuffer[32]; // SHA-256 is 32 bytes
    DWORD cbHash = sizeof(hashBuffer);
    BYTE fileBuffer[8192];
    DWORD bytesRead = 0;
    BOOL result = FALSE;

    status = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, NULL, 0);
    if (!NT_SUCCESS(status)) {
        return FALSE;
    }

    status = BCryptCreateHash(hAlg, &hHash, NULL, 0, NULL, 0, 0);
    if (!NT_SUCCESS(status)) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return FALSE;
    }

    hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        BCryptDestroyHash(hHash);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return FALSE;
    }

    while (ReadFile(hFile, fileBuffer, sizeof(fileBuffer), &bytesRead, NULL) && bytesRead > 0) {
        status = BCryptHashData(hHash, fileBuffer, bytesRead, 0);
        if (!NT_SUCCESS(status)) {
            break;
        }
    }

    if (NT_SUCCESS(status)) {
        status = BCryptFinishHash(hHash, hashBuffer, cbHash, 0);
        if (NT_SUCCESS(status)) {
            if (hashLen >= 65) {
                for (DWORD i = 0; i < cbHash; i++) {
                    sprintf(outputHash + (i * 2), "%02x", hashBuffer[i]);
                }
                outputHash[64] = '\0';
                result = TRUE;
            }
        }
    }

    CloseHandle(hFile);
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);

    return result;
}

// Save Evidence Record
void saveEvidence(HWND hwnd)
{
    struct Evidence e;
    char tempID[30];
    char rawPath[300];
    char sanitizedPath[200];
    char outputHash[100];
    FILE *fp;

    // 1. Read and validate Evidence ID
    GetWindowText(hEvidenceID, tempID, sizeof(tempID));
    char *trimmedID = tempID;
    while (*trimmedID == ' ') trimmedID++;
    if (strlen(trimmedID) == 0) {
        MessageBox(hwnd, "Evidence ID is required.", "Input Validation Error", MB_OK | MB_ICONERROR);
        return;
    }
    e.evidenceID = atoi(trimmedID);

    // 2. Read and validate File Path
    GetWindowText(hFilePath, rawPath, sizeof(rawPath));
    sanitizePath(rawPath, sanitizedPath, sizeof(sanitizedPath));

    if (strlen(sanitizedPath) == 0) {
        MessageBox(hwnd, "File Path is required.", "Input Validation Error", MB_OK | MB_ICONERROR);
        return;
    }

    if (!fileExists(sanitizedPath)) {
        MessageBox(hwnd, "The specified file does not exist or is a directory.", "File Error", MB_OK | MB_ICONERROR);
        return;
    }

    // 3. Populate fields
    strncpy(e.filePath, sanitizedPath, sizeof(e.filePath));
    e.filePath[sizeof(e.filePath) - 1] = '\0';

    GetWindowText(hFileName, e.fileName, sizeof(e.fileName));
    e.fileName[sizeof(e.fileName) - 1] = '\0';
    if (strlen(e.fileName) == 0) {
        const char *pFileName = strrchr(e.filePath, '\\');
        if (!pFileName) pFileName = strrchr(e.filePath, '/');
        if (pFileName) pFileName++;
        else pFileName = e.filePath;

        strncpy(e.fileName, pFileName, sizeof(e.fileName));
        e.fileName[sizeof(e.fileName) - 1] = '\0';
    }

    GetWindowText(hInvestigator, e.investigator, sizeof(e.investigator));
    e.investigator[sizeof(e.investigator) - 1] = '\0';

    GetWindowText(hCaseID, e.caseID, sizeof(e.caseID));
    e.caseID[sizeof(e.caseID) - 1] = '\0';

    GetWindowText(hStatus, e.status, sizeof(e.status));
    e.status[sizeof(e.status) - 1] = '\0';

    // 4. Calculate File Size
    e.fileSize = getFileSize(e.filePath);
    if (e.fileSize == -1) {
        MessageBox(hwnd, "Unable to read size of target file.", "File Error", MB_OK | MB_ICONERROR);
        return;
    }

    // 5. Calculate SHA-256 Hash
    if (!calculateSHA256(e.filePath, outputHash, sizeof(outputHash))) {
        MessageBox(hwnd, "Failed to calculate SHA-256 hash for the file.", "Cryptographic Error", MB_OK | MB_ICONERROR);
        return;
    }
    strncpy(e.hash, outputHash, sizeof(e.hash));
    e.hash[sizeof(e.hash) - 1] = '\0';

    // 6. Write to database binary file
    fp = fopen("evidence.dat", "ab");
    if (fp == NULL) {
        MessageBox(hwnd, "Failed to open database file evidence.dat for writing.", "Database Error", MB_OK | MB_ICONERROR);
        return;
    }

    size_t written = fwrite(&e, sizeof(e), 1, fp);
    fclose(fp);

    if (written != 1) {
        MessageBox(hwnd, "Failed to write record to database file.", "Database Error", MB_OK | MB_ICONERROR);
        return;
    }

    MessageBox(hwnd, "Evidence Record saved successfully!", "Success", MB_OK | MB_ICONINFORMATION);

    // Refresh display
    loadEvidenceList(hListView);
    clearFields();
}

// Load Evidence records into ListView
void loadEvidenceList(HWND hwndLV)
{
    ListView_DeleteAllItems(hwndLV);

    FILE *fp = fopen("evidence.dat", "rb");
    if (fp == NULL) {
        return; // File doesn't exist yet, empty list is correct
    }

    struct Evidence e;
    int index = 0;

    while (fread(&e, sizeof(e), 1, fp) == 1)
    {
        LVITEM lvi;
        char szTemp[100];

        // Insert first subitem (ID)
        ZeroMemory(&lvi, sizeof(lvi));
        lvi.mask = LVIF_TEXT | LVIF_PARAM;
        lvi.iItem = index;
        lvi.iSubItem = 0;
        sprintf(szTemp, "%d", e.evidenceID);
        lvi.pszText = szTemp;
        lvi.lParam = (LPARAM)index;

        ListView_InsertItem(hwndLV, &lvi);

        // Insert other subitems
        ListView_SetItemText(hwndLV, index, 1, e.fileName);
        ListView_SetItemText(hwndLV, index, 2, e.filePath);

        sprintf(szTemp, "%ld", e.fileSize);
        ListView_SetItemText(hwndLV, index, 3, szTemp);

        ListView_SetItemText(hwndLV, index, 4, e.investigator);
        ListView_SetItemText(hwndLV, index, 5, e.caseID);
        ListView_SetItemText(hwndLV, index, 6, e.status);
        ListView_SetItemText(hwndLV, index, 7, e.hash);

        index++;
    }

    fclose(fp);
}

// Verify Evidence Integrity
void verifyEvidence(HWND hwnd)
{
    char inputID[30];
    GetWindowText(hEvidenceID, inputID, sizeof(inputID));

    char *trimmedID = inputID;
    while (*trimmedID == ' ') trimmedID++;
    if (strlen(trimmedID) == 0) {
        MessageBox(hwnd, "Please enter an Evidence ID to verify.", "Verification Info", MB_OK | MB_ICONINFORMATION);
        return;
    }

    int id = atoi(trimmedID);

    FILE *fp = fopen("evidence.dat", "rb");
    if (fp == NULL) {
        MessageBox(hwnd, "No database records found in evidence.dat.", "Verification Info", MB_OK | MB_ICONINFORMATION);
        return;
    }

    struct Evidence e;
    BOOL found = FALSE;

    while (fread(&e, sizeof(e), 1, fp) == 1)
    {
        if (e.evidenceID == id)
        {
            found = TRUE;

            if (!fileExists(e.filePath)) {
                char errMsg[300];
                sprintf(errMsg, "Evidence file not found at path:\n%s\n\nIntegrity cannot be verified.", e.filePath);
                MessageBox(hwnd, errMsg, "Verification Failed", MB_OK | MB_ICONERROR);
                fclose(fp);
                return;
            }

            char currentHash[100];
            if (!calculateSHA256(e.filePath, currentHash, sizeof(currentHash))) {
                MessageBox(hwnd, "Failed to calculate SHA-256 hash for the file.", "Cryptographic Error", MB_OK | MB_ICONERROR);
                fclose(fp);
                return;
            }

            fclose(fp);

            if (strcmp(currentHash, e.hash) == 0) {
                char msg[500];
                sprintf(msg, "Evidence Integrity VERIFIED\n\nFile Path: %s\nSaved SHA-256: %s\nCurrent SHA-256: %s", e.filePath, e.hash, currentHash);
                MessageBox(hwnd, msg, "Verification Success", MB_OK | MB_ICONINFORMATION);
            } else {
                char msg[500];
                sprintf(msg, "WARNING: FILE TAMPERED!\n\nFile Path: %s\nSaved SHA-256: %s\nCurrent SHA-256: %s", e.filePath, e.hash, currentHash);
                MessageBox(hwnd, msg, "CRITICAL: Integrity Compromised", MB_OK | MB_ICONWARNING);
            }
            return;
        }
    }

    fclose(fp);
    MessageBox(hwnd, "Evidence Record with specified ID not found.", "Info", MB_OK | MB_ICONWARNING);
}

// Initialize columns of ListView
void initListViewColumns(HWND hwndLV)
{
    LVCOLUMN lvc;
    lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

    lvc.iSubItem = 0;
    lvc.pszText = "ID";
    lvc.cx = 40;
    ListView_InsertColumn(hwndLV, 0, &lvc);

    lvc.iSubItem = 1;
    lvc.pszText = "File Name";
    lvc.cx = 110;
    ListView_InsertColumn(hwndLV, 1, &lvc);

    lvc.iSubItem = 2;
    lvc.pszText = "File Path";
    lvc.cx = 150;
    ListView_InsertColumn(hwndLV, 2, &lvc);

    lvc.iSubItem = 3;
    lvc.pszText = "Size (bytes)";
    lvc.cx = 80;
    ListView_InsertColumn(hwndLV, 3, &lvc);

    lvc.iSubItem = 4;
    lvc.pszText = "Investigator";
    lvc.cx = 100;
    ListView_InsertColumn(hwndLV, 4, &lvc);

    lvc.iSubItem = 5;
    lvc.pszText = "Case ID";
    lvc.cx = 80;
    ListView_InsertColumn(hwndLV, 5, &lvc);

    lvc.iSubItem = 6;
    lvc.pszText = "Status";
    lvc.cx = 80;
    ListView_InsertColumn(hwndLV, 6, &lvc);

    lvc.iSubItem = 7;
    lvc.pszText = "SHA-256 Hash";
    lvc.cx = 100;
    ListView_InsertColumn(hwndLV, 7, &lvc);
}

// Populate Edit controls from selected ListView row
void populateFieldsFromSelection(int itemIndex)
{
    char szText[250];

    ListView_GetItemText(hListView, itemIndex, 0, szText, sizeof(szText));
    SetWindowText(hEvidenceID, szText);

    ListView_GetItemText(hListView, itemIndex, 1, szText, sizeof(szText));
    SetWindowText(hFileName, szText);

    ListView_GetItemText(hListView, itemIndex, 2, szText, sizeof(szText));
    SetWindowText(hFilePath, szText);

    ListView_GetItemText(hListView, itemIndex, 4, szText, sizeof(szText));
    SetWindowText(hInvestigator, szText);

    ListView_GetItemText(hListView, itemIndex, 5, szText, sizeof(szText));
    SetWindowText(hCaseID, szText);

    ListView_GetItemText(hListView, itemIndex, 6, szText, sizeof(szText));
    SetWindowText(hStatus, szText);
}

// Clear all inputs
void clearFields()
{
    SetWindowText(hEvidenceID, "");
    SetWindowText(hFileName, "");
    SetWindowText(hFilePath, "");
    SetWindowText(hInvestigator, "");
    SetWindowText(hCaseID, "");
    SetWindowText(hStatus, "");
}

// EnumChildWindows font callback helper
BOOL CALLBACK SetFontProc(HWND hwndChild, LPARAM lParam)
{
    SendMessage(hwndChild, WM_SETFONT, (WPARAM)lParam, TRUE);
    return TRUE;
}

// Set Theme Font recursively to all children
void SetThemeFont(HWND hwndParent)
{
    if (!hNormalFont)
    {
        hNormalFont = CreateFont(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
    }
    if (hNormalFont)
    {
        SendMessage(hwndParent, WM_SETFONT, (WPARAM)hNormalFont, TRUE);
        EnumChildWindows(hwndParent, SetFontProc, (LPARAM)hNormalFont);
    }
}