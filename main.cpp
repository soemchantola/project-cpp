#include <raylib.h>

#define RAYGUI_IMPLEMENTATION
#include <raygui.h>
#include <cstring>
#include <cstdio>
#include <string>
#include <iostream>
using namespace std;

enum AppScreen {
    SCREEN_LOGIN = 0,
    SCREEN_DASHBOARD
};

enum DashboardTab {
    TAB_BOOK_ROOM = 0,
    TAB_MY_BOOKINGS
};

enum class RoomType {
    Hall = 0,
    Theory,
    Lab,
    Count
};

struct UserSession {
    char email[64];
    bool isLoggedIn;
};

struct Room {
    int id;
    RoomType type;
    char code[16];
    char name[32];
    int capacity;
    bool isOccupied;
    int selectedDateIdx;
    int selectedSlotIdx;
};

struct Booking {
    bool active;
    char roomCode[16];
    char roomName[32];
    char date[16];
    char timeSlot[20];
    char studentName[64];
    char studentId[32];
    int status; // 0 = RESERVED, 1 = CHECKED IN
};

enum LoginBox { BOX_NONE = 0, BOX_EMAIL, BOX_PASSWORD };
enum StudentInputField { FIELD_NONE = 0, FIELD_STUDENT_NAME, FIELD_STUDENT_ID };

constexpr int ROOM_TYPE_COUNT = static_cast<int>(RoomType::Count);

const char* GetRoomImagePath(RoomType type) {
    if (type == RoomType::Hall) {
        return "Hall.png";
    } else if (type == RoomType::Theory) {
        return "Theory.png";
    } else if (type == RoomType::Lab) {
        return "Lab.png";
    }
    return "";
}

RoomType InferRoomTypeFromCode(const Room* room) {
    if (room == nullptr || room->code[0] == '\0') {
        return RoomType::Theory;
    }

    if (room->code[0] == 'F') {
        return RoomType::Hall;
    } else if (room->code[0] == 'E') {
        return RoomType::Theory;
    } else if (room->code[0] == 'A') {
        return RoomType::Lab;
    }

    return RoomType::Theory;
}

void DrawRoomSchematic(int textureIndex, Rectangle box, const Texture2D roomTextures[ROOM_TYPE_COUNT], Font customFont) {
    DrawRectangleRec(box, (Color){ 238, 242, 247, 255 });
    DrawRectangleLinesEx(box, 1.5f, (Color){ 185, 195, 210, 255 });

    if (textureIndex >= 0 && textureIndex < ROOM_TYPE_COUNT && roomTextures[textureIndex].id > 0) {
        Texture2D tex = roomTextures[textureIndex];

        float scaleX = box.width / (float)tex.width;
        float scaleY = box.height / (float)tex.height;
        float scale = (scaleX < scaleY) ? scaleX : scaleY;

        float drawW = tex.width * scale;
        float drawH = tex.height * scale;
        Rectangle dest = {
            box.x + (box.width - drawW) * 0.5f,
            box.y + (box.height - drawH) * 0.5f,
            drawW,
            drawH
        };
        Rectangle source = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };

        DrawTexturePro(tex, source, dest, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    } else {
        DrawTextEx(customFont, "No Image", (Vector2){ box.x + 56, box.y + 44 }, 14, 1, GRAY);
    }
}

AppScreen UpdateAndDrawLoginScreen(Font customFont, UserSession &outUser, Texture2D logoTex)
{
    const int screenWidth = 1000;
    const int screenHeight = 1000;

    static LoginBox activeBox = BOX_EMAIL;
    static char emailText[64] = "\0";
    static char passwordText[64] = "\0";
    static int emailLetterCount = 0;
    static int passwordLetterCount = 0;

    Rectangle emailBoxBounds = { (float)screenWidth / 2 - 150, 350, 300, 40 };
    Rectangle passwordBoxBounds = { (float)screenWidth / 2 - 150, 430, 300, 40 };
    Rectangle submitButtonBounds = { (float)screenWidth / 2 - 150, 500, 300, 45 };

    Vector2 mousePoint = GetMousePosition();

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mousePoint, emailBoxBounds)) {
            activeBox = BOX_EMAIL;
        } else if (CheckCollisionPointRec(mousePoint, passwordBoxBounds)) {
            activeBox = BOX_PASSWORD;
        } else {
            activeBox = BOX_NONE;
        }
    }

    if (IsKeyPressed(KEY_TAB)) {
        if (activeBox == BOX_EMAIL) {
            activeBox = BOX_PASSWORD;
        } else {
            activeBox = BOX_EMAIL;
        }
    }

    int key = GetCharPressed();
    while (key > 0) {
        if (key >= 32 && key <= 125) {
            if (activeBox == BOX_EMAIL && emailLetterCount < 63) {
                emailText[emailLetterCount] = (char)key;
                emailText[emailLetterCount + 1] = '\0';
                emailLetterCount++;
            } else if (activeBox == BOX_PASSWORD && passwordLetterCount < 63) {
                passwordText[passwordLetterCount] = (char)key;
                passwordText[passwordLetterCount + 1] = '\0';
                passwordLetterCount++;
            }
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE)) {
        if (activeBox == BOX_EMAIL && emailLetterCount > 0) {
            emailLetterCount--;
            emailText[emailLetterCount] = '\0';
        } else if (activeBox == BOX_PASSWORD && passwordLetterCount > 0) {
            passwordLetterCount--;
            passwordText[passwordLetterCount] = '\0';
        }
    }

    bool isClicked = CheckCollisionPointRec(mousePoint, submitButtonBounds) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (isClicked || IsKeyPressed(KEY_ENTER)) {
        strcpy(outUser.email, emailText);
        outUser.isLoggedIn = true;
        return SCREEN_DASHBOARD;
    }

    if (logoTex.id > 0) {
        float targetWidth = 80.0f;
        float scale = targetWidth / (float)logoTex.width;
        Vector2 pos = { (float)screenWidth / 2.0f - (logoTex.width * scale) / 2.0f, 105.0f };
        DrawTextureEx(logoTex, pos, 0.0f, scale, WHITE);
    }

    DrawTextEx(customFont, "CAMPUS SPACE BOOKER",
               (Vector2){ (float)(screenWidth / 2 - MeasureTextEx(customFont, "CAMPUS SPACE BOOKER", 26, 1).x / 2), 200 },
               26, 1, DARKBLUE);

    DrawTextEx(customFont, "Sign in with your student account",
               (Vector2){ (float)(screenWidth / 2 - MeasureTextEx(customFont, "Sign in with your student account", 16, 1).x / 2), 240 },
               16, 1, GRAY);

    // Email Field
    DrawTextEx(customFont, "Campus Email", (Vector2){ emailBoxBounds.x, emailBoxBounds.y - 22 }, 14, 1, DARKGRAY);
    DrawRectangleRec(emailBoxBounds, LIGHTGRAY);
    DrawRectangleLinesEx(emailBoxBounds, 2, (activeBox == BOX_EMAIL) ? BLUE : GRAY);

    if (emailLetterCount == 0 && activeBox != BOX_EMAIL) {
        DrawTextEx(customFont, "student@university.edu", (Vector2){ emailBoxBounds.x + 10, emailBoxBounds.y + 10 }, 16, 1, GRAY);
    } else {
        DrawTextEx(customFont, emailText, (Vector2){ emailBoxBounds.x + 10, emailBoxBounds.y + 10 }, 16, 1, BLACK);
    }

    // Password Field
    DrawTextEx(customFont, "Password", (Vector2){ passwordBoxBounds.x, passwordBoxBounds.y - 22 }, 14, 1, DARKGRAY);
    DrawRectangleRec(passwordBoxBounds, LIGHTGRAY);
    DrawRectangleLinesEx(passwordBoxBounds, 2, (activeBox == BOX_PASSWORD) ? BLUE : GRAY);

    if (passwordLetterCount == 0 && activeBox != BOX_PASSWORD) {
        DrawTextEx(customFont, "••••••••", (Vector2){ passwordBoxBounds.x + 10, passwordBoxBounds.y + 10 }, 16, 1, GRAY);
    } else {
        char maskedPassword[64] = "\0";
        for (int i = 0; i < passwordLetterCount; i++) {
            maskedPassword[i] = '*';
        }
        maskedPassword[passwordLetterCount] = '\0';

        DrawTextEx(customFont, maskedPassword, (Vector2){ passwordBoxBounds.x + 10, passwordBoxBounds.y + 12 }, 16, 1, BLACK);
    }

    // Submit Button
    bool isHovered = CheckCollisionPointRec(mousePoint, submitButtonBounds);
    DrawRectangleRec(submitButtonBounds, isHovered ? BLUE : DARKBLUE);

    Vector2 btnTextSize = MeasureTextEx(customFont, "SIGN IN", 18, 1);
    DrawTextEx(customFont, "SIGN IN",
               (Vector2){ submitButtonBounds.x + (submitButtonBounds.width / 2 - btnTextSize.x / 2), submitButtonBounds.y + 13 },
               18, 1, WHITE);

    const char* hintText = "Press TAB to switch fields | Press ENTER to Submit";
    DrawTextEx(customFont, hintText,
               (Vector2){ (float)(screenWidth / 2 - MeasureTextEx(customFont, hintText, 12, 1).x / 2), 570 },
               12, 1, DARKGRAY);

    return SCREEN_LOGIN;
}

AppScreen UpdateAndDrawDashboard(Font customFont, UserSession &currentUser, const Texture2D roomTextures[ROOM_TYPE_COUNT])
{
    const int screenWidth = 1000;
    const int screenHeight = 1000;
    const char* dates[3] = { "2026-11-20", "2026-11-21", "2026-11-22" };
    const char* slots[4] = { "08:00 - 10:00", "10:00 - 12:00", "13:00 - 15:00", "15:00 - 17:00" };

    static DashboardTab currentTab = TAB_BOOK_ROOM;
    static int selectedCardIdx = 0;
    static char statusBanner[128] = "Select a date & time slot inside any room card to book.";

    // Student info modal state
    static bool showStudentModal = false;
    static int pendingRoomIdx = -1;
    static StudentInputField activeField = FIELD_STUDENT_NAME;
    static char studentNameInput[64] = "";
    static char studentIdInput[32] = "";
    static int nameLen = 0;
    static int idLen = 0;


    // [NEW] Scroll state variables
    static float scrollY = 0.0f;
    const float viewTop = 185.0f;
    const float viewHeight = 755.0f;
    const float scrollSpeed = 40.0f;

    // [NEW] Student info modal state variables
    static bool showStudentModal = false;
    static int pendingRoomIdx = -1;
    static StudentInputField activeField = FIELD_STUDENT_NAME;
    static char studentNameInput[64] = "";
    static char studentIdInput[32] = "";
    static int nameLen = 0;
    static int idLen = 0;

    // [NEW] Infer room types from room code prefixes via pointer
    for (int idx = 0; idx < 4; idx++) {
        rooms[idx].type = InferRoomTypeFromCode(&rooms[idx]);
    }

    static Room rooms[4] = {
        { 1, RoomType::Hall,   "F101", "Cosmo Hall",   150, false, 0, 0 },
        { 2, RoomType::Theory, "E203", "Theory Class",  60, false, 0, 1 },
        { 3, RoomType::Lab,    "A005", "Lab Class",     35, true,  0, 2 },
        { 4, RoomType::Hall,   "F202", "Jupiter Room",  45, false, 0, 0 }
    };

    for (int idx = 0; idx < 4; idx++) {
        rooms[idx].type = InferRoomTypeFromCode(&rooms[idx]);
    }

    static Booking bookings[10] = {
        { true, "F101", "Cosmo Hall", "2026-11-20", "08:00 - 10:00", "Default Student", "STU-0001", 0 }
    };
    static int bookingCount = 1;

    Vector2 mousePoint = GetMousePosition();

    char displayName[64];
    int i = 0;
    while (currentUser.email[i] != '\0' && currentUser.email[i] != '@' && i < 63) {
        displayName[i] = currentUser.email[i];
        i++;
    }
    displayName[i] = '\0';

    // --- TOP HEADER BAR ---
    DrawRectangle(0, 0, screenWidth, 70, WHITE);
    DrawLine(0, 70, screenWidth, 70, LIGHTGRAY);

    DrawTextEx(customFont, "CAMPUS SPACE BOOKER", (Vector2){ 40, 22 }, 22, 1, DARKBLUE);
    DrawTextEx(customFont, TextFormat("Student: %s", displayName), (Vector2){ 620, 26 }, 15, 1, DARKGRAY);

    Rectangle logoutBtn = { 870, 18, 90, 34 };
    bool hoverLogout = !showStudentModal && CheckCollisionPointRec(mousePoint, logoutBtn);
    DrawRectangleRec(logoutBtn, hoverLogout ? RED : (Color){ 200, 45, 45, 255 });
    DrawTextEx(customFont, "Log Out", (Vector2){ logoutBtn.x + 16, logoutBtn.y + 9 }, 14, 1, WHITE);

    if (!showStudentModal && ((hoverLogout && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ESCAPE))) {
        currentUser.isLoggedIn = false;
        scrollY = 0.0f; // [NEW] Reset scroll on logout
        return SCREEN_LOGIN;
    }

    // --- TAB NAVIGATION ---
    Rectangle tab1Btn = { 40, 90, 180, 38 };
    Rectangle tab2Btn = { 230, 90, 200, 38 };

    if (!showStudentModal) {
        if (CheckCollisionPointRec(mousePoint, tab1Btn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) currentTab = TAB_BOOK_ROOM;
        if (CheckCollisionPointRec(mousePoint, tab2Btn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) currentTab = TAB_MY_BOOKINGS;
    }

    DrawRectangleRec(tab1Btn, (currentTab == TAB_BOOK_ROOM) ? DARKBLUE : LIGHTGRAY);
    DrawTextEx(customFont, "Book Room (Grid)", (Vector2){ tab1Btn.x + 22, tab1Btn.y + 11 }, 15, 1, (currentTab == TAB_BOOK_ROOM) ? WHITE : DARKGRAY);

    DrawRectangleRec(tab2Btn, (currentTab == TAB_MY_BOOKINGS) ? DARKBLUE : LIGHTGRAY);
    DrawTextEx(customFont, TextFormat("My Bookings (%d)", bookingCount), (Vector2){ tab2Btn.x + 28, tab2Btn.y + 11 }, 15, 1, (currentTab == TAB_MY_BOOKINGS) ? WHITE : DARKGRAY);

    // Status Banner
    DrawRectangle(40, 142, 920, 34, (Color){ 232, 240, 254, 255 });
    DrawRectangleLines(40, 142, 920, 34, (Color){ 180, 205, 245, 255 });
    DrawTextEx(customFont, statusBanner, (Vector2){ 55, 151 }, 14, 1, DARKBLUE);

    // --- [NEW] SCROLL INPUT & CLAMPING ---
    const float cardW = 448.0f;
    const float cardH = 355.0f;
    const float startX = 40.0f;
    const float startY = 195.0f;
    const float gap = 24.0f;

    // --- TAB 1: 2x2 ROOM + BOOKING GRID ---
    if (currentTab == TAB_BOOK_ROOM) {
        if (!showStudentModal && IsKeyPressed(KEY_TAB)) {
            selectedCardIdx = (selectedCardIdx + 1) % 4;
        }

        const float cardW = 448;
        const float cardH = 355;
        const float startX = 40;
        const float startY = 195;
        const float gap = 24;

        for (int idx = 0; idx < 4; idx++) {
            int col = idx % 2;
            int row = idx / 2;
            Rectangle card = { startX + col * (cardW + gap), startY + row * (cardH + gap), cardW, cardH };

            if (!showStudentModal && CheckCollisionPointRec(mousePoint, card) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                selectedCardIdx = idx;
            }

            DrawRectangleRec(card, WHITE);
            DrawRectangleLinesEx(card, (selectedCardIdx == idx) ? 2.5f : 1.5f, (selectedCardIdx == idx) ? BLUE : LIGHTGRAY);

            DrawTextEx(customFont, TextFormat("%s - %s", rooms[idx].code, rooms[idx].name), (Vector2){ card.x + 16, card.y + 14 }, 16, 1, DARKBLUE);

            Rectangle badge = { card.x + cardW - 108, card.y + 12, 92, 24 };
            DrawRectangleRec(badge, rooms[idx].isOccupied ? (Color){ 254, 226, 226, 255 } : (Color){ 220, 252, 231, 255 });
            DrawTextEx(customFont, rooms[idx].isOccupied ? "OCCUPIED" : "AVAILABLE",
                       (Vector2){ badge.x + 10, badge.y + 5 }, 11, 1,
                       rooms[idx].isOccupied ? RED : DARKGREEN);

            Rectangle picBox = { card.x + 16, card.y + 48, 180, 105 };
            int textureIdx = static_cast<int>(rooms[idx].type);
            DrawRoomSchematic(textureIdx, picBox, roomTextures, customFont);
            DrawTextEx(customFont, TextFormat("Capacity: %d Students", rooms[idx].capacity), (Vector2){ card.x + 16, card.y + 160 }, 13, 1, DARKGRAY);
            DrawTextEx(customFont, "Whiteboard | AC | Wi-Fi", (Vector2){ card.x + 16, card.y + 180 }, 12, 1, GRAY);

            float infoX = card.x + 210;
            DrawTextEx(customFont, "Booking Date:", (Vector2){ infoX, card.y + 48 }, 13, 1, DARKGRAY);
            Rectangle dateBtn = { infoX, card.y + 68, 220, 34 };
            DrawRectangleRec(dateBtn, LIGHTGRAY);
            DrawRectangleLines(dateBtn.x, dateBtn.y, dateBtn.width, dateBtn.height, GRAY);
            DrawTextEx(customFont, TextFormat("%s [Click]", dates[rooms[idx].selectedDateIdx]), (Vector2){ dateBtn.x + 10, dateBtn.y + 9 }, 13, 1, BLACK);

            if (!showStudentModal && CheckCollisionPointRec(mousePoint, dateBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                rooms[idx].selectedDateIdx = (rooms[idx].selectedDateIdx + 1) % 3;
            }

            DrawTextEx(customFont, "Time Slot:", (Vector2){ infoX, card.y + 112 }, 13, 1, DARKGRAY);
            Rectangle slotBtn = { infoX, card.y + 132, 220, 34 };
            DrawRectangleRec(slotBtn, LIGHTGRAY);
            DrawRectangleLines(slotBtn.x, slotBtn.y, slotBtn.width, slotBtn.height, GRAY);
            DrawTextEx(customFont, TextFormat("%s [Click]", slots[rooms[idx].selectedSlotIdx]), (Vector2){ slotBtn.x + 10, slotBtn.y + 9 }, 13, 1, BLACK);

            if (!showStudentModal && CheckCollisionPointRec(mousePoint, slotBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                rooms[idx].selectedSlotIdx = (rooms[idx].selectedSlotIdx + 1) % 4;
            }

            Rectangle bookBtn = { card.x + 16, card.y + cardH - 54, cardW - 32, 38 };
            bool canBook = !rooms[idx].isOccupied;
            bool hoverBook = !showStudentModal && CheckCollisionPointRec(mousePoint, bookBtn);

            DrawRectangleRec(bookBtn, canBook ? (hoverBook ? BLUE : DARKBLUE) : GRAY);
            const char* btnLabel = canBook ? "Confirm Book Room" : "Room Currently Occupied";
            Vector2 lblSize = MeasureTextEx(customFont, btnLabel, 15, 1);
            DrawTextEx(customFont, btnLabel, (Vector2){ bookBtn.x + (bookBtn.width / 2 - lblSize.x / 2), bookBtn.y + 11 }, 15, 1, WHITE);

            bool triggerBook = !showStudentModal && (
                (canBook && hoverBook && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
                (canBook && selectedCardIdx == idx && IsKeyPressed(KEY_ENTER))
            );

            if (triggerBook && bookingCount < 10) {
                pendingRoomIdx = idx;
                showStudentModal = true;
                activeField = FIELD_STUDENT_NAME;

                // Pre-fill student name from email prefix if available
                strcpy(studentNameInput, displayName);
                nameLen = (int)strlen(studentNameInput);
                studentIdInput[0] = '\0';
                idLen = 0;
            }
        }
    }
    // --- TAB 2: MY BOOKINGS (CHECK-IN / CHECK-OUT / CANCEL) ---
    else {
        float rowY = 195;
        if (bookingCount == 0) {
            DrawTextEx(customFont, "No active reservations. Switch to 'Book Room (Grid)' to reserve a space.", (Vector2){ 40, 220 }, 16, 1, GRAY);
        }

        for (int b = 0; b < bookingCount; b++) {
            Rectangle rowBox = { 40, rowY, 920, 74 };
            DrawRectangleRec(rowBox, WHITE);
            DrawRectangleLinesEx(rowBox, 1.5f, LIGHTGRAY);

            DrawTextEx(customFont, TextFormat("%s - %s", bookings[b].roomCode, bookings[b].roomName), (Vector2){ rowBox.x + 20, rowBox.y + 14 }, 17, 1, DARKBLUE);
            DrawTextEx(customFont, TextFormat("Date: %s | Slot: %s | %s (%s)",
                                             bookings[b].date, bookings[b].timeSlot,
                                             bookings[b].studentName, bookings[b].studentId),
                       (Vector2){ rowBox.x + 20, rowBox.y + 42 }, 14, 1, DARKGRAY);

            Rectangle stPill = { rowBox.x + 480, rowBox.y + 22, 120, 30 };
            DrawRectangleRec(stPill, (bookings[b].status == 0) ? (Color){ 254, 243, 199, 255 } : (Color){ 220, 252, 231, 255 });
            DrawTextEx(customFont, (bookings[b].status == 0) ? "RESERVED" : "CHECKED IN",
                       (Vector2){ stPill.x + 14, stPill.y + 8 }, 13, 1,
                       (bookings[b].status == 0) ? ORANGE : DARKGREEN);

            Rectangle actionBtn = { rowBox.x + 620, rowBox.y + 19, 140, 36 };
            bool hoverAct = !showStudentModal && CheckCollisionPointRec(mousePoint, actionBtn);
            DrawRectangleRec(actionBtn, hoverAct ? BLUE : DARKBLUE);
            DrawTextEx(customFont, (bookings[b].status == 0) ? "Check In" : "Check Out",
                       (Vector2){ actionBtn.x + 32, actionBtn.y + 10 }, 14, 1, WHITE);

            if (hoverAct && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (bookings[b].status == 0) {
                    bookings[b].status = 1;
                    snprintf(statusBanner, sizeof(statusBanner), "Checked in to %s.", bookings[b].roomCode);
                } else {
                    for (int r = 0; r < 4; r++) {
                        if (strcmp(rooms[r].code, bookings[b].roomCode) == 0) rooms[r].isOccupied = false;
                    }
                    snprintf(statusBanner, sizeof(statusBanner), "Checked out of %s. Room is now available.", bookings[b].roomCode);
                    for (int k = b; k < bookingCount - 1; k++) bookings[k] = bookings[k + 1];
                    bookingCount--;
                    b--;
                    continue;
                }
            }

            Rectangle cancelBtn = { rowBox.x + 775, rowBox.y + 19, 125, 36 };
            bool hoverCancel = !showStudentModal && CheckCollisionPointRec(mousePoint, cancelBtn);
            DrawRectangleRec(cancelBtn, hoverCancel ? RED : (Color){ 200, 45, 45, 255 });
            DrawTextEx(customFont, "Cancel", (Vector2){ cancelBtn.x + 36, cancelBtn.y + 10 }, 14, 1, WHITE);

            if (hoverCancel && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                for (int r = 0; r < 4; r++) {
                    if (strcmp(rooms[r].code, bookings[b].roomCode) == 0) rooms[r].isOccupied = false;
                }
                snprintf(statusBanner, sizeof(statusBanner), "Cancelled booking for %s.", bookings[b].roomCode);
                for (int k = b; k < bookingCount - 1; k++) bookings[k] = bookings[k + 1];
                bookingCount--;
                b--;
                continue;
            }

            rowY += 88;
        }
    }

    // --- STUDENT INFO MODAL OVERLAY ---
    if (showStudentModal && pendingRoomIdx >= 0 && pendingRoomIdx < 4) {
        DrawRectangle(0, 0, screenWidth, screenHeight, (Color){ 0, 0, 0, 120 });

        Rectangle modal = { 260, 290, 480, 320 };
        DrawRectangleRec(modal, WHITE);
        DrawRectangleLinesEx(modal, 2.0f, DARKBLUE);

        DrawTextEx(customFont,
                   TextFormat("Student Info - %s (%s)", rooms[pendingRoomIdx].code, dates[rooms[pendingRoomIdx].selectedDateIdx]),
                   (Vector2){ modal.x + 24, modal.y + 20 }, 18, 1, DARKBLUE);

        Rectangle nameBox = { modal.x + 24, modal.y + 85, 432, 38 };
        Rectangle idBox   = { modal.x + 24, modal.y + 160, 432, 38 };
        Rectangle confirmModalBtn = { modal.x + 24, modal.y + 235, 206, 44 };
        Rectangle cancelModalBtn  = { modal.x + 250, modal.y + 235, 206, 44 };

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mousePoint, nameBox)) activeField = FIELD_STUDENT_NAME;
            else if (CheckCollisionPointRec(mousePoint, idBox)) activeField = FIELD_STUDENT_ID;
        }
        if (IsKeyPressed(KEY_TAB)) {
            activeField = (activeField == FIELD_STUDENT_NAME) ? FIELD_STUDENT_ID : FIELD_STUDENT_NAME;
        }

        int ch = GetCharPressed();
        while (ch > 0) {
            if (ch >= 32 && ch <= 125) {
                if (activeField == FIELD_STUDENT_NAME && nameLen < 63) {
                    studentNameInput[nameLen++] = (char)ch;
                    studentNameInput[nameLen] = '\0';
                } else if (activeField == FIELD_STUDENT_ID && idLen < 31) {
                    studentIdInput[idLen++] = (char)ch;
                    studentIdInput[idLen] = '\0';
                }
            }
            ch = GetCharPressed();
        }

        if (IsKeyPressed(KEY_BACKSPACE)) {
            if (activeField == FIELD_STUDENT_NAME && nameLen > 0) {
                studentNameInput[--nameLen] = '\0';
            } else if (activeField == FIELD_STUDENT_ID && idLen > 0) {
                studentIdInput[--idLen] = '\0';
            }
        }

        DrawTextEx(customFont, "Student Full Name:", (Vector2){ nameBox.x, nameBox.y - 22 }, 14, 1, DARKGRAY);
        DrawRectangleRec(nameBox, LIGHTGRAY);
        DrawRectangleLinesEx(nameBox, 2, (activeField == FIELD_STUDENT_NAME) ? BLUE : GRAY);
        DrawTextEx(customFont, studentNameInput, (Vector2){ nameBox.x + 10, nameBox.y + 10 }, 15, 1, BLACK);

        DrawTextEx(customFont, "Student ID:", (Vector2){ idBox.x, idBox.y - 22 }, 14, 1, DARKGRAY);
        DrawRectangleRec(idBox, LIGHTGRAY);
        DrawRectangleLinesEx(idBox, 2, (activeField == FIELD_STUDENT_ID) ? BLUE : GRAY);
        DrawTextEx(customFont, studentIdInput, (Vector2){ idBox.x + 10, idBox.y + 10 }, 15, 1, BLACK);

        DrawRectangleRec(confirmModalBtn, DARKBLUE);
        DrawTextEx(customFont, "Submit Booking", (Vector2){ confirmModalBtn.x + 42, confirmModalBtn.y + 12 }, 15, 1, WHITE);

        DrawRectangleRec(cancelModalBtn, (Color){ 200, 45, 45, 255 });
        DrawTextEx(customFont, "Cancel", (Vector2){ cancelModalBtn.x + 76, cancelModalBtn.y + 12 }, 15, 1, WHITE);

        bool submitted = CheckCollisionPointRec(mousePoint, confirmModalBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        bool cancelled = CheckCollisionPointRec(mousePoint, cancelModalBtn) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        if (submitted) {
            if (nameLen == 0 || idLen == 0) {
                snprintf(statusBanner, sizeof(statusBanner), "Please enter both Student Name and Student ID.");
            } else {
                bookings[bookingCount].active = true;
                strcpy(bookings[bookingCount].roomCode, rooms[pendingRoomIdx].code);
                strcpy(bookings[bookingCount].roomName, rooms[pendingRoomIdx].name);
                strcpy(bookings[bookingCount].date, dates[rooms[pendingRoomIdx].selectedDateIdx]);
                strcpy(bookings[bookingCount].timeSlot, slots[rooms[pendingRoomIdx].selectedSlotIdx]);
                strcpy(bookings[bookingCount].studentName, studentNameInput);
                strcpy(bookings[bookingCount].studentId, studentIdInput);
                bookings[bookingCount].status = 0;
                bookingCount++;

                rooms[pendingRoomIdx].isOccupied = true;
                snprintf(statusBanner, sizeof(statusBanner), "Booked %s for %s (%s)!",
                         rooms[pendingRoomIdx].code, studentNameInput, studentIdInput);

                showStudentModal = false;
                pendingRoomIdx = -1;
            }
        } else if (cancelled) {
            showStudentModal = false;
            pendingRoomIdx = -1;
        }
    }

    DrawTextEx(customFont, "Shortcuts: [TAB] Cycle Room Card | [ENTER] Book Selected Room | [ESC] Log Out",
               (Vector2){ 40, 960 }, 13, 1, DARKGRAY);

    return SCREEN_DASHBOARD;
}

int main() {
    const int screenWidth = 1000;
    const int screenHeight = 1000;

    InitWindow(screenWidth, screenHeight, "Smart Campus App");

    Font customFont = LoadFontEx("Poppins-BlackItalic.ttf", 32, 0, 250);
    SetTextureFilter(customFont.texture, TEXTURE_FILTER_BILINEAR);

    Texture2D loginLogo = LoadTexture("assets/campus_logo.png");
    if (loginLogo.id > 0) {
        SetTextureFilter(loginLogo, TEXTURE_FILTER_BILINEAR);
    }

    Texture2D roomTextures[ROOM_TYPE_COUNT];
    for (int r = 0; r < ROOM_TYPE_COUNT; r++) {
        RoomType type = static_cast<RoomType>(r);
        roomTextures[r] = LoadTexture(GetRoomImagePath(type));
        if (roomTextures[r].id > 0) {
            SetTextureFilter(roomTextures[r], TEXTURE_FILTER_BILINEAR);
        }
    }

    AppScreen currentScreen = SCREEN_LOGIN;
    UserSession currentUser = { "", false };

    SetTargetFPS(60);
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground((Color){ 243, 244, 246, 255 });

        if (currentScreen == SCREEN_LOGIN) {
            currentScreen = UpdateAndDrawLoginScreen(customFont, currentUser, loginLogo);
        } else if (currentScreen == SCREEN_DASHBOARD) {
            currentScreen = UpdateAndDrawDashboard(customFont, currentUser, roomTextures);
        }

        EndDrawing();
    }

    for (int r = 0; r < ROOM_TYPE_COUNT; r++) {
        UnloadTexture(roomTextures[r]);
    }
    UnloadTexture(loginLogo);
    UnloadFont(customFont);
    CloseWindow();

    return 0;
}