#include <cmath>
#include <string>
#include <vector>
#include "raylib.h"
using namespace std;

/* Example drawing program to show a menu
*/

const auto title = "drawing";
int windowWidth = 800;
int windowHeight = 600;
int targetFPS = 60;
int state = 0; //0 means default, 1 means menu
int substate = 0;
Texture2D menu;
float cooldownTime = 0; //in seconds
int cooldownFrames = floor(static_cast<float>(targetFPS)*cooldownTime);
bool showFPS = true;
bool showCollisionBoxes = true;

int brushSize = 5;

//input elements
//textboxes
struct input_text_box {
    int id = -1;
    bool exists = false;
    Vector2 position = Vector2(0, 0);
    Vector2 size = Vector2(0, 0);
    string value;
    string name;
    bool selected = false;
    int cooldown = 0;
    int valueMaxLength = 5;
    Color backgroundColor = WHITE;
    Color selectedBackgroundColor = BLUE;
    Color textColor = BLACK;
    Color selectedTextColor = BLACK;
};
vector<input_text_box> inputTextBoxes;
int boxSelectedId = -1; //box id, otherwise -1 if none selected
input_text_box createInputTextBox (const int id, const int x, const int y, const int width, const int height, const string &value, const string &name, const Color BackgroundColor, const Color textColor) {
    input_text_box box;
    box.id = id;
    box.exists = true;
    box.value = value;
    box.name = name;
    box.backgroundColor = BackgroundColor;
    box.textColor = textColor;
    box.position = Vector2(x, y);
    box.size = Vector2(width, height);

    return box;
}
void drawInputTextBox (const input_text_box &box) {
    //draw background
    Color bgColor;
    if (box.selected) bgColor = box.selectedBackgroundColor;
    else bgColor = box.backgroundColor;
    DrawRectangleV(box.position, box.size, bgColor);

    //draw value
    const int fontSize = floor(box.size.y*0.9f);
    const auto valueText = box.value.c_str();
    const int valueTextWidth = MeasureText(valueText, fontSize);
    const int boxWidth = static_cast<int>(box.size.x);
    int vx = static_cast<int>(box.position.x);
    if (valueTextWidth < boxWidth) {
        vx += boxWidth - valueTextWidth - 5;
    }
    DrawText(valueText ,vx, static_cast<int>(box.position.y), fontSize, box.textColor);

    //draw name
    const auto nameText = box.name.c_str();
    const int nameTextWidth = MeasureText(nameText, fontSize);
    int tx = static_cast<int>(box.position.x);
    tx -= nameTextWidth+5;
    DrawText(nameText , tx, static_cast<int>(box.position.y), fontSize, box.textColor);

}
//buttons
struct input_button {
    int id = -1;
    bool exists = false;
    Vector2 position = Vector2(0, 0);
    float radius = 0;
    bool value = false;
    string name;
    Color backgroundColor = WHITE;
    Color selectedBackgroundColor = BLUE;
    Color textColor = BLACK;
    int cooldown = 0;
};
vector<input_button> inputButtons;
input_button createInputButton (const int id, const int x, const int y, const float radius, const bool value, const string &name, const Color BackgroundColor) {
    input_button button;
    button.id = id;
    button.exists = true;
    button.value = value;
    button.name = name;
    button.backgroundColor = BackgroundColor;
    button.position = Vector2(x, y);
    button.radius = radius;


    return button;
}
void drawInputButton (const input_button &button) {
    //draw background
    Color bgColor;
    if (button.value) bgColor = button.selectedBackgroundColor;
    else bgColor = button.backgroundColor;
    DrawCircleV(button.position, button.radius+5, BLACK);
    DrawCircleV(button.position, button.radius+3, WHITE);
    DrawCircleV(button.position, button.radius, bgColor);

    //draw name
    const int fontSize = floor(button.radius*3);
    const auto nameText = button.name.c_str();
    const int nameTextWidth = MeasureText(nameText, fontSize);
    int tx = static_cast<int>(button.position.x);
    tx -= nameTextWidth + static_cast<int>(floor(10 + button.radius));
    DrawText(nameText , tx, floor(button.position.y - button.radius), fontSize, button.textColor);

}


//small helpers
string IntToString(const int &value) {
    string convertedString = to_string(value);
    return convertedString;
}
int alignLeft(const int width) {
    return windowWidth - width;
}
bool isInsideRect(const Vector2 &foreground, const Vector2 &backgroundPos, const Vector2 &backgroundSize) {
    if (backgroundSize.x <= 0 || backgroundSize.y <= 0) return false;
    if (showCollisionBoxes) DrawRectangleV(backgroundPos, backgroundSize, RED);
    if (auto [x, y] = Vector2(backgroundPos.x+backgroundSize.x, backgroundPos.y+backgroundSize.y); foreground.x <= x && foreground.y <= y && foreground.x >= backgroundPos.x && foreground.y >= backgroundPos.y) {
        return true;
    }
    return false;
}

void buildMenu() {
    inputTextBoxes.push_back(createInputTextBox(0, alignLeft(100), 20, 80, 35, IntToString(windowWidth), "Window Width", GRAY, BLACK));
    inputTextBoxes.push_back(createInputTextBox(1, alignLeft(100), 60, 80, 35, IntToString(windowHeight), "Window Height", GRAY, BLACK));
    inputTextBoxes.push_back(createInputTextBox(2, alignLeft(100), 100, 80, 35, IntToString(targetFPS), "target FPS", GRAY, BLACK));
    inputButtons.push_back(createInputButton(0, alignLeft(30), 160, 10, showFPS, "Show FPS", WHITE));
    inputButtons.push_back(createInputButton(1, alignLeft(30), 200, 10, showCollisionBoxes, "show Collision Boxes", WHITE));
    inputTextBoxes.push_back(createInputTextBox(3, alignLeft(100), 250, 80, 35, IntToString(brushSize), "Brush Size", GRAY, BLACK));
}
void handleMenuClicks(const Vector2 mousePos) {
    {
        //check if mouse click is inside input box
        for (input_text_box& box : inputTextBoxes) {
            if (isInsideRect(mousePos, box.position, box.size) && box.cooldown <= 0) {
                box.cooldown = cooldownFrames;
                if (!box.selected) {
                    //deselect other boxes
                    for (input_text_box& boxj : inputTextBoxes) {
                        boxj.selected = false;
                    }
                    box.selected = true;
                    boxSelectedId = box.id;
                }
                else {
                    box.selected = false;
                    boxSelectedId = -1;
                }
                break;
            }
        }
        for (input_button& button : inputButtons) {
            const auto radius = static_cast<float>(button.radius);
            const auto buttonSize = Vector2(radius*2, radius*2);
            const auto buttonPosition = Vector2(floor(button.position.x - radius), floor(button.position.y - radius));
            if (isInsideRect(mousePos, buttonPosition, buttonSize) && button.cooldown <= 0) {
                button.cooldown = cooldownFrames;
                button.value = !button.value;

                switch (button.id) {
                    case 0 : {
                        showFPS = !showFPS;
                        break;
                    }
                    case 1 : {
                        showCollisionBoxes = !showCollisionBoxes;
                        break;
                    }
                    default: {
                        break;
                    }
                }

                break;
            }
        }
    }
}
void handleMenuTextInput() {
    input_text_box *selectedBox = nullptr;

    for (input_text_box& box : inputTextBoxes) {
        if (box.id == boxSelectedId) {
            selectedBox = &box; // Assign the address of the matching box
            break;
        }
    }

    if (selectedBox != nullptr) {
        int charPressed = 0;
        if (IsKeyPressed(KEY_BACKSPACE)) {
            if (!selectedBox->value.empty()) {
                selectedBox->value.pop_back(); // 4. Use -> for pointers
            }
        }
        if (IsKeyPressed(KEY_ENTER)) {
            const int value = stoi(selectedBox->value);
            switch (int id = selectedBox->id) {
                case -1  : {
                    break;
                }
                case 0 : {
                    windowWidth = value;
                    SetWindowSize(windowWidth, windowHeight);
                    break;
                }
                case 1 : {
                    windowHeight = value;
                    SetWindowSize(windowWidth, windowHeight);
                    break;
                }
                case 2 : {
                    targetFPS = value;
                    SetTargetFPS(targetFPS);
                    break;
                }
                case 3 : {
                    brushSize = value;
                    break;
                }
                default: {
                    break;
                }
            }
        }
        while ((charPressed = GetCharPressed()) > 0) {
            if (const char newChar = static_cast<char>(charPressed); charPressed >= 32 && charPressed <= 125 && newChar != '\n' && selectedBox->value.size() < selectedBox->valueMaxLength) {
                selectedBox->value.push_back(newChar);
            }
        }
    }
}

//main functions
void handleInput() {
    //mouse
    Vector2 mousePos = GetMousePosition();
    if (IsMouseButtonPressed(0)) {
        if (state == 1) {
            handleMenuClicks(mousePos);
        }
    }
    //keys
    if (boxSelectedId != -1) {
        handleMenuTextInput();
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (state == 0) {
            state = 1;
            buildMenu();
        }
        else if (state == 1) {
            state = 0;
            inputTextBoxes.clear();
            inputButtons.clear();
        }
    }
}

void draw() {
    if (state == 1) {
        for (const input_text_box &box : inputTextBoxes) {
            if (!box.exists) continue;
            drawInputTextBox(box);
        }
        for (const input_button &button : inputButtons) {
            if (!button.exists) continue;
            drawInputButton(button);
        }
    }
    if (showFPS) {
        const int fps = GetFPS();
        char fpsText[50];
        sprintf(fpsText, "FPS: %i", fps);
        DrawText(fpsText, 0, 0, 30, BLACK);
    }
}

int main() {
    //SetWindowSize(width, height);
    InitWindow(windowWidth, windowHeight, title);
    SetTargetFPS(targetFPS);
    SetExitKey(KEY_F4);
    RenderTexture2D target = LoadRenderTexture(windowWidth, windowHeight);
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        draw();
        if (state == 0) {
            BeginTextureMode(target);
            const Vector2 mousePos = GetMousePosition();
            const Vector2 mouseDelta = GetMouseDelta();
            const auto MouseStartPos = Vector2(mousePos.x-mouseDelta.x, mousePos.y-mouseDelta.y);
            Color color;
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                color = ORANGE;
            }
            else if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
                color = WHITE;
            }
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)||IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
                DrawLineEx(MouseStartPos, mousePos, brushSize*2, color);
                DrawCircleV(mousePos, brushSize, color);
            }
            EndTextureMode();
            DrawTextureRec(target.texture,
                   (Rectangle){ 0, 0, static_cast<float>(target.texture.width), static_cast<float>(-target.texture.height) },
                   (Vector2){ 0, 0 },
                   WHITE);
        }
        if (IsKeyPressed(KEY_BACKSPACE)) {
            target = LoadRenderTexture(windowWidth, windowHeight);
        }
        EndDrawing();
        handleInput();

    }
    CloseWindow();
    return 0;
}