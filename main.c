#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define MAX_NODES 8

typedef struct Node {
    int data;
    struct Node *next;
} Node;

Node *head = NULL;

Color BG         = {18, 20, 40, 255};
Color PANEL      = {30, 34, 62, 255};
Color MUTED      = {160, 165, 190, 255};

Color COL_CYAN   = {55, 225, 255, 255};
Color COL_PINK   = {255, 95, 205, 255};
Color COL_PURPLE = {175, 120, 255, 255};
Color COL_GREEN  = {75, 240, 155, 255};
Color COL_YELLOW = {255, 220, 65, 255};
Color COL_RED    = {255, 85, 120, 255};
Color COL_ORANGE = {255, 155, 75, 255};
Color COL_WHITE  = {250, 247, 255, 255};

char valueText[20] = "10";
char posText[20] = "1";
int activeField = 0;
int category = 0;

char status[180] = "Welcome! Insert a node to begin.";
char operation[50] = "Ready";
char complexity[20] = "O(1)";

int highlightIndex = -1;
int traversalActive = 0;
int traversalShown = 0;
float traversalTimer = 0.0f;
float highlightTimer = 0.0f;

/* Visual feedback animations */
float nodeJumpTimer = 0.0f;
int animatedNodeIndex = -1;
float successTimer = 0.0f;
float errorTimer = 0.0f;
float celebrationTime = 0.0f;

/* Offsets keep the complete 1200x760 interface centered when maximized. */
float layoutOffsetX = 0.0f;
float layoutOffsetY = 0.0f;

Color nodeColors[MAX_NODES] = {
    {55, 225, 255, 255},
    {255, 95, 205, 255},
    {175, 120, 255, 255},
    {75, 240, 155, 255},
    {255, 155, 75, 255},
    {255, 220, 65, 255},
    {255, 85, 120, 255},
    {90, 190, 255, 255}
};

int countNodes(void)
{
    int count = 0;
    Node *temp = head;

    while (temp != NULL) {
        count++;
        temp = temp->next;
    }

    return count;
}

void setStatus(const char *op, const char *time,
               const char *message)
{
    snprintf(operation, sizeof(operation), "%s", op);
    snprintf(complexity, sizeof(complexity), "%s", time);
    snprintf(status, sizeof(status), "%s", message);

    /* Detect success/error messages and trigger a full-window effect. */
    if (strstr(message, "Invalid") ||
        strstr(message, "empty") ||
        strstr(message, "failed") ||
        strstr(message, "limit") ||
        strstr(message, "not found")) {
        errorTimer = 1.35f;
        successTimer = 0.0f;
    } else if (strstr(message, "inserted") ||
               strstr(message, "successfully") ||
               strstr(message, "Value found") ||
               strstr(message, "completed") ||
               strstr(message, "reversed") ||
               strstr(message, "Total nodes:") ||
               strstr(message, "Displaying")) {
        successTimer = 1.6f;
        errorTimer = 0.0f;
        celebrationTime = 0.0f;
    }
}

int getValue(void)
{
    return atoi(valueText);
}

int getPosition(void)
{
    return atoi(posText);
}

void insertBeginning(int value)
{
    if (countNodes() >= MAX_NODES) {
        setStatus("Insert", "O(1)", "Maximum node limit reached!");
        return;
    }

    Node *newNode = malloc(sizeof(Node));

    if (newNode == NULL) {
        setStatus("Insert", "O(1)", "Memory allocation failed!");
        return;
    }

    newNode->data = value;
    newNode->next = head;
    head = newNode;

    setStatus("Insert Beginning", "O(1)",
              "Node inserted at the beginning!");
    highlightIndex = 0;
    highlightTimer = 1.5f;
    animatedNodeIndex = 0;
    nodeJumpTimer = 0.85f;
    traversalActive = 0;
}

void insertEnd(int value)
{
    if (countNodes() >= MAX_NODES) {
        setStatus("Insert", "O(n)", "Maximum node limit reached!");
        return;
    }

    Node *newNode = malloc(sizeof(Node));

    if (newNode == NULL) {
        setStatus("Insert", "O(n)", "Memory allocation failed!");
        return;
    }

    newNode->data = value;
    newNode->next = NULL;

    if (head == NULL) {
        head = newNode;
    } else {
        Node *temp = head;

        while (temp->next != NULL) {
            temp = temp->next;
        }

        temp->next = newNode;
    }

    setStatus("Insert End", "O(n)",
              "Node inserted at the end!");
    highlightIndex = countNodes() - 1;
    highlightTimer = 1.5f;
    animatedNodeIndex = highlightIndex;
    nodeJumpTimer = 0.85f;
    traversalActive = 0;
}

void insertPosition(int value, int pos)
{
    int count = countNodes();

    if (pos < 1 || pos > count + 1) {
        setStatus("Insert Position", "O(n)",
                  "Invalid position! Use 1 to count + 1.");
        return;
    }

    if (count >= MAX_NODES) {
        setStatus("Insert", "O(n)", "Maximum node limit reached!");
        return;
    }

    if (pos == 1) {
        insertBeginning(value);
        return;
    }

    Node *newNode = malloc(sizeof(Node));

    if (newNode == NULL) {
        setStatus("Insert", "O(n)", "Memory allocation failed!");
        return;
    }

    Node *temp = head;

    for (int i = 1; i < pos - 1; i++) {
        temp = temp->next;
    }

    newNode->data = value;
    newNode->next = temp->next;
    temp->next = newNode;

    setStatus("Insert Position", "O(n)",
              "Node inserted at the selected position!");
    highlightIndex = pos - 1;
    highlightTimer = 1.5f;
    animatedNodeIndex = highlightIndex;
    nodeJumpTimer = 0.85f;
    traversalActive = 0;
}

void deleteBeginning(void)
{
    if (head == NULL) {
        setStatus("Delete Beginning", "O(1)", "List is empty!");
        return;
    }

    Node *temp = head;
    head = head->next;
    free(temp);

    setStatus("Delete Beginning", "O(1)",
              "First node deleted successfully!");
    traversalActive = 0;
    highlightIndex = -1;
}

void deleteEnd(void)
{
    if (head == NULL) {
        setStatus("Delete End", "O(n)", "List is empty!");
        return;
    }

    if (head->next == NULL) {
        free(head);
        head = NULL;
    } else {
        Node *temp = head;

        while (temp->next->next != NULL) {
            temp = temp->next;
        }

        free(temp->next);
        temp->next = NULL;
    }

    setStatus("Delete End", "O(n)",
              "Last node deleted successfully!");
    traversalActive = 0;
    highlightIndex = -1;
}

void deletePosition(int pos)
{
    int count = countNodes();

    if (pos < 1 || pos > count) {
        setStatus("Delete Position", "O(n)",
                  "Invalid position! Check the list length.");
        return;
    }

    if (pos == 1) {
        deleteBeginning();
        return;
    }

    Node *temp = head;

    for (int i = 1; i < pos - 1; i++) {
        temp = temp->next;
    }

    Node *removed = temp->next;
    temp->next = removed->next;
    free(removed);

    setStatus("Delete Position", "O(n)",
              "Node deleted from the selected position!");
    traversalActive = 0;
    highlightIndex = -1;
}

void searchValue(int value)
{
    Node *temp = head;
    int index = 0;

    while (temp != NULL) {
        if (temp->data == value) {
            highlightIndex = index;
            highlightTimer = 2.0f;

            setStatus("Search", "O(n)",
                      "Value found! The matching node is highlighted.");
            traversalActive = 0;
            return;
        }

        temp = temp->next;
        index++;
    }

    highlightIndex = -1;
    setStatus("Search", "O(n)", "Value not found in the list!");
    traversalActive = 0;
}

void startTraversal(void)
{
    if (head == NULL) {
        setStatus("Traversal", "O(n)",
                  "List is empty! Insert nodes first.");
        return;
    }

    traversalActive = 1;
    traversalShown = 0;
    traversalTimer = 0.0f;
    highlightIndex = -1;

    setStatus("Traversal", "O(n)",
              "Traversal started: visiting nodes one by one.");
}

void reverseList(void)
{
    Node *previous = NULL;
    Node *current = head;
    Node *nextNode = NULL;

    while (current != NULL) {
        nextNode = current->next;
        current->next = previous;
        previous = current;
        current = nextNode;
    }

    head = previous;
    traversalActive = 0;
    highlightIndex = -1;

    setStatus("Reverse", "O(n)", "Linked list reversed successfully!");
}

void resetList(void)
{
    Node *temp;

    while (head != NULL) {
        temp = head;
        head = head->next;
        free(temp);
    }

    traversalActive = 0;
    traversalShown = 0;
    highlightIndex = -1;

    setStatus("Reset", "O(n)", "List cleared successfully!");
}

int button(Rectangle r, const char *label, Color color)
{
    Vector2 mouse = GetMousePosition();
    int hover = CheckCollisionPointRec(mouse, r);

    DrawRectangleRounded(r, 0.22f, 8,
                         hover ? color : PANEL);

    DrawRectangleRoundedLines(r, 0.22f, 8, color);

    int fontSize = 16;
    int textWidth = MeasureText(label, fontSize);

    DrawText(label,
             (int)(r.x + (r.width - textWidth) / 2),
             (int)(r.y + (r.height - fontSize) / 2),
             fontSize, hover ? BG : COL_WHITE);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void drawInput(Rectangle r, const char *label,
               char *text, int field)
{
    Color border = activeField == field ? COL_CYAN : COL_PURPLE;

    DrawText(label, (int)r.x, (int)r.y - 24, 16, COL_WHITE);
    DrawRectangleRounded(r, 0.15f, 6, PANEL);
    DrawRectangleRoundedLines(r, 0.15f, 6, border);

    DrawText(text, (int)r.x + 12, (int)r.y + 10, 20, COL_YELLOW);

    if (CheckCollisionPointRec(GetMousePosition(), r) &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        activeField = field;
    }
}

void handleTextInput(void)
{
    if (IsKeyPressed(KEY_BACKSPACE)) {
        char *text = activeField == 1 ? valueText : posText;
        int length = (int)strlen(text);

        if (length > 0) {
            text[length - 1] = '\0';
        }
    }

    int key = GetCharPressed();

    while (key > 0) {
        if (key >= '0' && key <= '9') {
            char *text = activeField == 1 ? valueText : posText;
            size_t length = strlen(text);

            if (length < 8) {
                text[length] = (char)key;
                text[length + 1] = '\0';
            }
        }

        key = GetCharPressed();
    }
}

void drawList(int screenWidth, int screenHeight)
{
    Rectangle panel = {
        (screenWidth - 1140) / 2.0f, 420.0f + layoutOffsetY,
        1140.0f, (float)screenHeight - (420.0f + layoutOffsetY) - 25.0f
    };

    DrawRectangleRounded(panel, 0.04f, 8, PANEL);
    DrawText("LINKED LIST VISUALIZATION",
             (int)(layoutOffsetX + 50), (int)(layoutOffsetY + 438), 22, COL_CYAN);

    int total = countNodes();
    int visible = total;

    if (traversalActive) {
        visible = traversalShown;
    }

    if (total == 0) {
        DrawText("HEAD  ->  NULL",
                 screenWidth / 2 - 95, (int)(layoutOffsetY + 530), 24, COL_WHITE);
        return;
    }

    if (traversalActive && visible == 0) {
        DrawText("Starting traversal from HEAD...",
                 (int)(layoutOffsetX + 55), (int)(layoutOffsetY + 510), 20, COL_YELLOW);
    }

    float nodeWidth = 88.0f;
    float nodeHeight = 65.0f;
    float gap = 45.0f;
    float totalWidth = total * nodeWidth + (total - 1) * gap;
    float startX = (screenWidth - totalWidth) / 2.0f;
    float nodeY = 520.0f + layoutOffsetY;

    Node *temp = head;
    int index = 0;

    while (temp != NULL && index < visible) {
        float x = startX + index * (nodeWidth + gap);

        Color c = nodeColors[index % MAX_NODES];

        if (highlightIndex == index) {
            c = COL_YELLOW;
        }

        float jumpOffset = 0.0f;
        if (index == animatedNodeIndex && nodeJumpTimer > 0.0f) {
            float progress = 1.0f - nodeJumpTimer / 0.85f;
            jumpOffset = -105.0f * sinf(progress * PI);
        }
        float currentY = nodeY + jumpOffset;
        Rectangle node = {x, currentY, nodeWidth, nodeHeight};

        DrawRectangleRounded(node, 0.15f, 8, c);
        DrawRectangleRoundedLines(node, 0.15f, 8, COL_WHITE);

        DrawText(TextFormat("%d", temp->data),
                 (int)(x + nodeWidth / 2 -
                       MeasureText(TextFormat("%d", temp->data), 23) / 2),
                 (int)(currentY + 19), 23, BG);

        if (index == 0) {
            DrawText("HEAD", (int)x + 20, (int)currentY - 25, 15, COL_GREEN);
        }

        if (temp->next != NULL) {
            float nextJumpOffset = 0.0f;
            if (index + 1 == animatedNodeIndex && nodeJumpTimer > 0.0f) {
                float progress = 1.0f - nodeJumpTimer / 0.85f;
                nextJumpOffset = -105.0f * sinf(progress * PI);
            }
            float nextY = nodeY + nextJumpOffset;
            Vector2 arrowStart = {x + nodeWidth, currentY + nodeHeight / 2};
            Vector2 arrowTip = {x + nodeWidth + gap, nextY + nodeHeight / 2};
            DrawLineEx(arrowStart,
                       (Vector2){arrowTip.x - 5, arrowTip.y},
                       3.0f, COL_PINK);
            DrawTriangle(
                arrowTip,
                (Vector2){arrowTip.x - 10, arrowTip.y - 6},
                (Vector2){arrowTip.x - 10, arrowTip.y + 6},
                COL_PINK
            );
        }

        temp = temp->next;
        index++;
    }

    if (!traversalActive || visible >= total) {
        float nullX = startX + total * (nodeWidth + gap);

        if (nullX + 65 < screenWidth) {
            DrawText("NULL", (int)nullX, (int)nodeY + 22, 20, COL_RED);
        }
    }

    if (traversalActive) {
        DrawText(TextFormat("Traversal progress: %d / %d",
                            traversalShown, total),
                 (int)(layoutOffsetX + 50), screenHeight - 28, 16, COL_YELLOW);
    }
}

void drawFeedbackOverlay(int screenWidth, int screenHeight)
{
    if (successTimer <= 0.0f && errorTimer <= 0.0f) {
        return;
    }

    float timer = successTimer > 0.0f ? successTimer : errorTimer;
    float alpha = 0.72f * (timer > 0.25f ? 1.0f : timer / 0.25f);
    Color veil = successTimer > 0.0f
        ? (Color){8, 45, 42, (unsigned char)(alpha * 185)}
        : (Color){65, 12, 30, (unsigned char)(alpha * 190)};
    Color mark = successTimer > 0.0f ? COL_GREEN : COL_RED;

    DrawRectangle(0, 0, screenWidth, screenHeight, veil);

    float pulse = 1.0f + 0.06f * sinf((float)GetTime() * 9.0f);
    float cx = screenWidth / 2.0f;
    float cy = screenHeight / 2.0f - 25.0f;

    if (successTimer > 0.0f) {
        /* Large glowing check mark and celebratory confetti. */
        for (int i = 0; i < 5; i++) {
            DrawLineEx((Vector2){cx - 100, cy + 5},
                       (Vector2){cx - 35, cy + 70},
                       15.0f + i * 3.0f, (Color){75, 240, 155, 28});
            DrawLineEx((Vector2){cx - 35, cy + 70},
                       (Vector2){cx + 115, cy - 95},
                       15.0f + i * 3.0f, (Color){75, 240, 155, 28});
        }
        DrawLineEx((Vector2){cx - 100, cy + 5},
                   (Vector2){cx - 35, cy + 70},
                   13.0f * pulse, mark);
        DrawLineEx((Vector2){cx - 35, cy + 70},
                   (Vector2){cx + 115, cy - 95},
                   13.0f * pulse, mark);

        for (int i = 0; i < 34; i++) {
            float px = (float)((i * 97 + (int)(GetTime() * 120)) % screenWidth);
            float py = (float)((i * 53 + (int)(GetTime() * 180)) % screenHeight);
            Color confetti = nodeColors[i % MAX_NODES];
            DrawRectangle((int)px, (int)py, 7, 12, confetti);
        }

        const char *title = "SUCCESS!";
        DrawText(title, (int)(cx - MeasureText(title, 42) / 2),
                 (int)(cy + 115), 42, COL_GREEN);
        const char *subtitle = "Operation completed successfully";
        DrawText(subtitle, (int)(cx - MeasureText(subtitle, 20) / 2),
                 (int)(cy + 165), 20, COL_WHITE);
    } else {
        /* Huge red X for invalid or failed operations. */
        DrawLineEx((Vector2){cx - 100, cy - 100},
                   (Vector2){cx + 100, cy + 100},
                   32.0f * pulse, (Color){255, 85, 120, 55});
        DrawLineEx((Vector2){cx + 100, cy - 100},
                   (Vector2){cx - 100, cy + 100},
                   32.0f * pulse, (Color){255, 85, 120, 55});
        DrawLineEx((Vector2){cx - 85, cy - 85},
                   (Vector2){cx + 85, cy + 85},
                   19.0f * pulse, mark);
        DrawLineEx((Vector2){cx + 85, cy - 85},
                   (Vector2){cx - 85, cy + 85},
                   19.0f * pulse, mark);

        const char *title = "ERROR!";
        DrawText(title, (int)(cx - MeasureText(title, 42) / 2),
                 (int)(cy + 120), 42, COL_RED);
        DrawText(status, (int)(cx - MeasureText(status, 20) / 2),
                 (int)(cy + 170), 20, COL_WHITE);
    }
}

int main(void)
{
    const int initialWidth = 1200;
    const int initialHeight = 760;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(initialWidth, initialHeight,
               "Singly Linked List Visualizer");
    SetWindowMinSize(1200, 700);
    SetWindowState(FLAG_WINDOW_MAXIMIZED);
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        /* Read the actual window dimensions every frame, including maximize/resize. */
        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();
        layoutOffsetX = (screenWidth > 1200) ? (screenWidth - 1200) / 2.0f : 0.0f;
        layoutOffsetY = (screenHeight - 760) / 2.0f;
        float dt = GetFrameTime();

        if (nodeJumpTimer > 0.0f) {
            nodeJumpTimer -= dt;
            if (nodeJumpTimer <= 0.0f) {
                nodeJumpTimer = 0.0f;
                animatedNodeIndex = -1;
            }
        }
        if (successTimer > 0.0f) successTimer -= dt;
        if (errorTimer > 0.0f) errorTimer -= dt;

        handleTextInput();

        if (highlightTimer > 0.0f) {
            highlightTimer -= dt;

            if (highlightTimer <= 0.0f) {
                highlightIndex = -1;
            }
        }

        if (traversalActive) {
            traversalTimer += dt;

            if (traversalTimer >= 0.8f) {
                traversalTimer = 0.0f;
                traversalShown++;

                highlightIndex = traversalShown - 1;
                highlightTimer = 0.75f;

                if (traversalShown >= countNodes()) {
                    traversalActive = 0;
                    setStatus("Traversal", "O(n)",
                              "Traversal completed! All nodes visited.");
                }
            }
        }

        BeginDrawing();
        ClearBackground(BG);

        DrawRectangleGradientH(0, 0, screenWidth, 6, COL_CYAN, COL_PINK);

        DrawText("SINGLY LINKED LIST VISUALIZER",
                 (int)(layoutOffsetX + 30), (int)(layoutOffsetY + 22), 28, COL_WHITE);
        DrawText("Interactive Data Structures and Algorithms",
                 (int)(layoutOffsetX + 32), (int)(layoutOffsetY + 58), 17, COL_CYAN);

        Rectangle categories[4] = {
            {layoutOffsetX + 30, layoutOffsetY + 95, 165, 42},
            {layoutOffsetX + 205, layoutOffsetY + 95, 165, 42},
            {layoutOffsetX + 380, layoutOffsetY + 95, 165, 42},
            {layoutOffsetX + 555, layoutOffsetY + 95, 205, 42}
        };

        const char *categoryNames[4] = {
            "INSERT", "SEARCH", "DELETE", "TOOLS / RESET"
        };

        Color categoryColors[4] = {
            COL_CYAN, COL_YELLOW, COL_RED, COL_PURPLE
        };

        for (int i = 0; i < 4; i++) {
            if (button(categories[i], categoryNames[i],
                       categoryColors[i])) {
                category = i;
                activeField = 0;
            }
        }

        drawInput((Rectangle){layoutOffsetX + 30, layoutOffsetY + 185, 150, 42},
                  "VALUE", valueText, 1);

        drawInput((Rectangle){layoutOffsetX + 205, layoutOffsetY + 185, 150, 42},
                  "POSITION", posText, 2);

        DrawText("Enter digits after selecting a field.",
                 (int)(layoutOffsetX + 385), (int)(layoutOffsetY + 201), 17, MUTED);

        Rectangle b1 = {layoutOffsetX + 30, layoutOffsetY + 265, 180, 42};
        Rectangle b2 = {layoutOffsetX + 220, layoutOffsetY + 265, 180, 42};
        Rectangle b3 = {layoutOffsetX + 410, layoutOffsetY + 265, 180, 42};
        Rectangle b4 = {layoutOffsetX + 600, layoutOffsetY + 265, 180, 42};
        Rectangle b5 = {layoutOffsetX + 790, layoutOffsetY + 265, 180, 42};
        Rectangle b6 = {layoutOffsetX + 980, layoutOffsetY + 265, 180, 42};

        if (category == 0) {
            if (button(b1, "Insert Beginning", COL_CYAN))
                insertBeginning(getValue());

            if (button(b2, "Insert End", COL_PINK))
                insertEnd(getValue());

            if (button(b3, "Insert Position", COL_PURPLE))
                insertPosition(getValue(), getPosition());

            DrawText("Insert at beginning, end, or a 1-based position.",
                     (int)(layoutOffsetX + 30), (int)(layoutOffsetY + 320), 17, MUTED);
        }
        else if (category == 1) {
            if (button(b1, "Search Value", COL_YELLOW))
                searchValue(getValue());

            DrawText("Enter a value and click Search Value.",
                     (int)(layoutOffsetX + 30), (int)(layoutOffsetY + 320), 17, MUTED);
        }
        else if (category == 2) {
            if (button(b1, "Delete Beginning", COL_RED))
                deleteBeginning();

            if (button(b2, "Delete End", COL_ORANGE))
                deleteEnd();

            if (button(b3, "Delete Position", COL_PINK))
                deletePosition(getPosition());

            DrawText("Delete from beginning, end, or a 1-based position.",
                     (int)(layoutOffsetX + 30), (int)(layoutOffsetY + 320), 17, MUTED);
        }
        else {
            if (button(b1, "Traversal", COL_PINK))
                startTraversal();

            if (button(b2, "Display List", COL_CYAN)) {
                traversalActive = 0;
                setStatus("Display", "O(n)",
                          "Displaying the complete linked list.");
            }

            if (button(b3, "Count Nodes", COL_GREEN)) {
                traversalActive = 0;
                setStatus("Count", "O(n)",
                          TextFormat("Total nodes: %d", countNodes()));
            }

            if (button(b4, "Reverse", COL_PURPLE))
                reverseList();

            if (button(b5, "Reset List", COL_RED))
                resetList();

            if (button(b6, "Stop Traversal", COL_ORANGE)) {
                traversalActive = 0;
                setStatus("Traversal", "O(n)",
                          "Traversal stopped by user.");
            }

            DrawText("Traversal visits nodes one by one from HEAD to NULL.",
                     (int)(layoutOffsetX + 30), (int)(layoutOffsetY + 320), 17, MUTED);
        }

        Rectangle statusPanel = {(screenWidth - 1140) / 2.0f, layoutOffsetY + 355, 1140, 52};

        DrawRectangleRounded(statusPanel, 0.15f, 8, PANEL);
        DrawRectangleRoundedLines(statusPanel, 0.15f, 8, COL_PURPLE);

        DrawText(operation, (int)(layoutOffsetX + 45), (int)(layoutOffsetY + 364), 17, COL_YELLOW);
        DrawText(complexity, (int)(layoutOffsetX + 45), (int)(layoutOffsetY + 385), 14, COL_CYAN);
        DrawText(status, (int)(layoutOffsetX + 190), (int)(layoutOffsetY + 372), 17, COL_WHITE);

        drawList(screenWidth, screenHeight);

        DrawText("ESC: Exit", (int)(layoutOffsetX + 30), (int)(layoutOffsetY + 730), 14, MUTED);
        DrawText(TextFormat("Nodes: %d / %d",
                            countNodes(), MAX_NODES),
                 (int)(layoutOffsetX + 1030), (int)(layoutOffsetY + 730), 14, COL_GREEN);

        drawFeedbackOverlay(screenWidth, screenHeight);

        EndDrawing();
    }

    resetList();
    CloseWindow();

    return 0;
}