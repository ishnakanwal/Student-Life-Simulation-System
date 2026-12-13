#include "raylib.h"   // Graphics, window, input
#include <string>     // Player name and messages
#include <cstdlib>    // rand
#include <ctime>      // time for random seed
using namespace std;

const int DAYS = 15, BANK = 10;   // Semester length, number of quiz questions
const int WB = 8, SHIFT_BOOKS = 6; // Library books available, books per shift
const int EXAM = 5;                // Questions in the final exam
const float SHIFT_TIME = 20.0f;    // Seconds allowed for one work shift

struct Student { string name; int energy, knowledge, money, social, stress; };
struct Question { const char* text; const char* option[3]; int correct; };
struct Book { const char* title; int shelf; };   // shelf: 0 Computing, 1 History, 2 Fiction

const char* shelves[3] = { "Computing", "History", "Fiction" };
const Color shelfColour[3] = { SKYBLUE, GOLD, PINK };
const char* moves[3] = { "Rock", "Paper", "Scissors" };   // Game night moves

// Books the student can shelve at the library
const Book books[WB] = {
    { "C++ for Beginners", 0 },{ "World War II", 1 },{ "Romeo and Juliet", 2 },{ "Intro to Algorithms", 0 },
    { "Ancient Egypt", 1 },{ "The Great Gatsby", 2 },{ "Python Basics", 0 },{ "The Cold War", 1 } };

// Question bank (correct answer is 1-3)
const Question quiz[BANK] = {
    { "What is 7 + 5?",{ "10", "12", "14" }, 2 },
    { "What is 6 x 3?",{ "18", "9", "63" }, 1 },
    { "Which one shows text in C++?",{ "cin", "int", "cout" }, 3 },
    { "What ends a C++ statement?",{ "A dot", "A semicolon", "A comma" }, 2 },
    { "Which one is used to type?",{ "Keyboard", "Monitor", "Speaker" }, 1 },
    { "What is 20 - 8?",{ "11", "14", "12" }, 3 },
    { "What is 15 / 3?",{ "5", "3", "12" }, 1 },
    { "Which one holds whole numbers?",{ "string", "int", "bool" }, 2 },
    { "Which one takes input in C++?",{ "cout", "return", "cin" }, 3 },
    { "What is the brain of a computer?",{ "CPU", "Mouse", "Printer" }, 1 } };

// Final exam questions (separate from the study bank)
const Question exam[EXAM] = {
    { "What is 9 x 4?",{ "36", "32", "40" }, 1 },
    { "Which one starts a one-line comment?",{ "::", "**", "//" }, 3 },
    { "Which loop repeats code?",{ "if", "for", "return" }, 2 },
    { "What is 50 / 5?",{ "5", "15", "10" }, 3 },
    { "Which type stores decimal numbers?",{ "double", "int", "bool" }, 1 } };

// Keeps a value between low and high
int keepInRange(int v, int lo = 0, int hi = 100) { return v < lo ? lo : v > hi ? hi : v; }

// Draws a labelled percentage bar
void drawBar(int y, const char* label, int v, Color c) {
    DrawText(label, 40, y, 20, BLACK);
    DrawRectangle(180, y, 300, 20, LIGHTGRAY);
    DrawRectangle(180, y, v * 3, 20, c);
    DrawText(TextFormat("%d%%", v), 495, y, 20, BLACK);
}

// Button clickable by mouse or keyboard key
bool button(int x, int y, const char* text, int key, Color c) {
    Rectangle box = { (float)x, (float)y, 300, 45 };
    DrawRectangleRec(box, c);
    DrawText(text, x + 20, y + 12, 20, WHITE);
    return (CheckCollisionPointRec(GetMousePosition(), box) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(key);
}

// Final performance percentage
int finalPercentage(Student s) {
    return keepInRange((s.knowledge * 40 + s.energy * 15 + s.money * 15 + s.social * 15 + (100 - s.stress) * 15) / 100);
}

// Daily expenses, then moves to the next day
void finishDay(Student& s, int& day, string& msg, int choice) {
    s.money = keepInRange(s.money - 5);
    if (choice != 4) s.social = keepInRange(s.social - 5);
    if (s.money == 0 || s.social == 0) {
        s.stress = keepInRange(s.stress + 5);
        msg = "Low money or social life increased stress!";
    }
    day++;
}

// Applies an activity's effects (energy, knowledge, money, social, stress)
// Work pay is added after the shift, based on how well the player did
void doAction(Student& s, int choice) {
    static const int d[5][5] = { { 0 },{ -20, 5, 0, 0, 5 },{ 40, 0, 0, 0, -10 },{ -20, 0, 0, 0, 5 },{ -15, 0, -10, 15, -15 } };
    int* f[5] = { &s.energy, &s.knowledge, &s.money, &s.social, &s.stress };
    for (int i = 0; i < 5; i++) *f[i] = keepInRange(*f[i] + d[choice][i]);
}

int main() {
    srand(time(0));
    InitWindow(750, 530, "Student Life Simulator");
    SetTargetFPS(60);

    Student s;
    bool newGame = true, typingName = false, inStudy = false, inWork = false, inSocial = false, inExam = false, examDone = false;
    int day = 1, question = 0, score = 0, choice = 0, answer = 0;
    int sq[2] = { 0, 1 }, prev[2] = { -1, -1 };   // Current and previous study questions
    int wStart = 0, wi = 0, wCorrect = 0;     // Work shift: first book, books done, correct shelves
    float wTime = 0;                          // Work shift: time left
    int sr = 0, sw = 0;                       // Game night: rounds played, rounds won
    int eq = 0, escore = -1;                  // Final exam: current question, score (-1 = not taken)
    string message, result, wMsg, sMsg;
    Color bar = SKYBLUE;

    while (!WindowShouldClose()) {

        // Reset everything for a new game
        if (newGame) {
            s = { "", 100, 0, 50, 50, 0 };
            day = 1; question = 0; score = 0;
            typingName = true; inStudy = inWork = inSocial = newGame = false;
            inExam = examDone = false; escore = -1;
            message = "Choose what to do today."; result = "";
            bar = SKYBLUE; prev[0] = prev[1] = -1;
        }
        choice = answer = 0;

        BeginDrawing();
        ClearBackground(RAYWHITE);

        // NAME INPUT SCREEN
        if (typingName) {
            int ch = GetCharPressed();
            if (ch >= 32 && ch <= 126 && s.name.length() < 12) s.name += (char)ch;
            if (IsKeyPressed(KEY_BACKSPACE) && !s.name.empty()) s.name.pop_back();
            if (IsKeyPressed(KEY_ENTER) && !s.name.empty()) typingName = false;
            DrawText("WELCOME TO STUDENT LIFE!", 170, 150, 28, DARKBLUE);
            DrawText("Enter your name and press Enter", 190, 210, 22, BLACK);
            DrawRectangle(225, 260, 300, 45, BLUE);
            DrawText(s.name.c_str(), 245, 270, 24, WHITE);
        }

        // STUDY SCREEN
        else if (inStudy) {
            const Question& q = quiz[sq[question]];
            DrawText("STUDY SESSION", 250, 35, 30, DARKBLUE);
            DrawText(TextFormat("Question %d of 2", question + 1), 75, 110, 22, GRAY);
            DrawText(q.text, 75, 160, 24, BLACK);
            // Three answer buttons (keys 1-3)
            for (int i = 0; i < 3; i++)
                if (button(75, 220 + i * 65, TextFormat("%d) %s", i + 1, q.option[i]), KEY_ONE + i, BLUE)) answer = i + 1;
            DrawText("Answer both questions to finish studying.", 75, 430, 18, DARKGRAY);
            DrawText(result.c_str(), 75, 465, 22, DARKBLUE);
        }

        // WORK SCREEN: shelve books in the right section before time runs out
        else if (inWork) {
            wTime -= GetFrameTime();
            const Book& b = books[(wStart + wi * 3) % WB];   // Step of 3 gives 6 different books
            DrawText("LIBRARY SHIFT", 260, 20, 30, DARKBLUE);

            // Timer bar turns red when time is almost up
            DrawRectangle(175, 65, 400, 18, LIGHTGRAY);
            DrawRectangle(175, 65, keepInRange((int)(wTime * 20), 0, 400), 18, wTime < 5 ? RED : GREEN);
            DrawText(TextFormat("Book %d of %d   |   Time: %d s", wi + 1, SHIFT_BOOKS, (int)wTime + 1), 215, 95, 20, GRAY);

            // The current book card
            DrawRectangle(225, 135, 300, 90, BEIGE);
            DrawRectangleLines(225, 135, 300, 90, DARKBROWN);
            DrawText(b.title, 225 + (300 - MeasureText(b.title, 24)) / 2, 168, 24, DARKBROWN);

            // Three shelves: pick the right one for this book
            DrawText("Which shelf does it belong on?", 215, 240, 20, BLACK);
            for (int i = 0; i < 3; i++)
                if (button(225, 275 + i * 55, TextFormat("%d) %s shelf", i + 1, shelves[i]), KEY_ONE + i, shelfColour[i])) {
                    bool right = (i == b.shelf);
                    wCorrect += right;
                    wMsg = right ? "Shelved perfectly!" : TextFormat("Oops! That was %s.", shelves[b.shelf]);
                    wi++;
                }
            DrawText(wMsg.c_str(), 225, 455, 22, DARKGREEN);

            // Shift ends when all books are done or time runs out
            if (wi == SHIFT_BOOKS || wTime <= 0) {
                inWork = false;
                doAction(s, 3);
                s.money = keepInRange(s.money + 10 + wCorrect * 5);   // Pay depends on performance
                finishDay(s, day, message, 3);
                message = TextFormat("Shift over! %d of %d books shelved correctly.", wCorrect, SHIFT_BOOKS);
                bar = ORANGE;
            }
        }

        // SOCIAL SCREEN: 3 rounds of rock-paper-scissors with friends
        else if (inSocial) {
            DrawText("GAME NIGHT WITH FRIENDS", 190, 50, 30, DARKBLUE);
            DrawText(TextFormat("Round %d of 3   |   Wins: %d", sr + 1, sw), 240, 120, 22, GRAY);
            DrawText("Pick your move:", 285, 170, 22, BLACK);
            for (int i = 0; i < 3; i++)
                if (button(225, 215 + i * 60, TextFormat("%d) %s", i + 1, moves[i]), KEY_ONE + i, PURPLE)) {
                    int f = rand() % 3, r = (i - f + 3) % 3;   // Friend's move; 0 draw, 1 win, 2 lose
                    sw += (r == 1); sr++;
                    sMsg = TextFormat("You: %s  Friend: %s - %s", moves[i], moves[f], r == 1 ? "You win!" : r == 0 ? "Draw!" : "You lose!");
                }
            DrawText(sMsg.c_str(), 150, 430, 22, DARKGREEN);

            // After 3 rounds, each win gives a social bonus
            if (sr == 3) {
                inSocial = false;
                doAction(s, 4);
                s.social = keepInRange(s.social + sw * 5);
                finishDay(s, day, message, 4);
                message = TextFormat("Game night over! You won %d of 3 rounds.", sw);
                bar = PURPLE;
            }
        }

        // FINAL EXAM SCREEN: 5 new questions, each correct answer adds knowledge
        else if (inExam) {
            const Question& q = exam[eq];
            DrawText("FINAL EXAM", 270, 35, 30, DARKBLUE);
            DrawText(TextFormat("Question %d of %d   |   Correct: %d", eq + 1, EXAM, escore), 75, 110, 22, GRAY);
            DrawText(q.text, 75, 160, 24, BLACK);
            for (int i = 0; i < 3; i++)
                if (button(75, 220 + i * 65, TextFormat("%d) %s", i + 1, q.option[i]), KEY_ONE + i, BLUE)) {
                    escore += (i + 1 == q.correct);
                    if (++eq == EXAM) { inExam = false; s.knowledge = keepInRange(s.knowledge + escore * 6); }
                }
        }

        // MAIN GAME SCREEN
        else if (day <= DAYS && s.stress < 100) {
            DrawText(TextFormat("STUDENT LIFE - DAY %d / %d", day, DAYS), 210, 20, 26, DARKBLUE);
            DrawText(TextFormat("Player: %s", s.name.c_str()), 40, 60, 20, BLACK);
            drawBar(100, "Energy", s.energy, bar);
            drawBar(135, "Knowledge", s.knowledge, bar);
            drawBar(170, "Money", s.money, bar);
            drawBar(205, "Social", s.social, bar);
            drawBar(240, "Stress", s.stress, bar);
            DrawText(message.c_str(), 40, 285, 18, DARKBLUE);
            DrawText("Choose your activity:", 40, 320, 20, BLACK);
            if (button(60, 350, "1) Study", KEY_ONE, BLUE)) choice = 1;
            if (button(390, 350, "2) Sleep", KEY_TWO, DARKGREEN)) choice = 2;
            if (button(60, 405, "3) Work", KEY_THREE, ORANGE)) choice = 3;
            if (button(390, 405, "4) Socialize", KEY_FOUR, PURPLE)) choice = 4;
            if (button(225, 460, "5) Quit", KEY_FIVE, GRAY)) choice = 5;
        }

        // FINAL RESULTS SCREEN
        else {
            int pct = finalPercentage(s);
            DrawText("SEMESTER COMPLETED!", 190, 45, 32, DARKBLUE);
            DrawText(TextFormat("Player: %s", s.name.c_str()), 270, 110, 22, BLACK);
            DrawText(TextFormat("Final Performance: %d%%", pct), 210, 165, 28, DARKGREEN);
            DrawRectangle(175, 220, 400, 25, LIGHTGRAY);
            DrawRectangle(175, 220, pct * 4, 25, GREEN);
            DrawText(escore >= 0 ? TextFormat("Knowledge: %d%%   Exam: %d/%d", s.knowledge, escore, EXAM)
                : TextFormat("Knowledge: %d%%", s.knowledge), 220, 275, 20, BLACK);
            // Ending depends on stress and final percentage
            if (s.stress >= 100) {
                DrawText("You experienced burnout!", 190, 320, 24, RED);
                DrawText("Remember to balance study and rest.", 155, 355, 18, DARKGRAY);
            }
            else if (pct >= 75) DrawText("EXCELLENT! Graduated with Honors!", 110, 320, 23, DARKGREEN);
            else if (pct >= 50) DrawText("Congratulations! You passed!", 155, 320, 23, DARKBLUE);
            else DrawText("You need another semester!", 165, 320, 23, ORANGE);
            if (button(225, 400, "R) Play Again", KEY_R, BLUE)) newGame = true;
            DrawText("Press ESC to close the game.", 245, 475, 18, GRAY);
        }
        EndDrawing();

        // Too tired to study or work
        if ((choice == 1 || choice == 3) && s.energy < 20) {
            message = "Too tired! Get some sleep first.";
            choice = 0;
        }

        // QUIT: jump to final results
        if (choice == 5) { day = DAYS + 1; examDone = true; }   // Quitting skips the exam

        // STUDY: pick two different questions, avoiding last session's
        else if (choice == 1) {
            inStudy = true; question = score = 0; result = "";
            do sq[0] = rand() % BANK; while (sq[0] == prev[0] || sq[0] == prev[1]);
            do sq[1] = rand() % BANK; while (sq[1] == sq[0] || sq[1] == prev[0] || sq[1] == prev[1]);
        }

        // WORK: start a new shift with a random first book and a fresh timer
        else if (choice == 3) {
            inWork = true; wi = wCorrect = 0; wTime = SHIFT_TIME;
            wStart = rand() % WB; wMsg = "";
        }

        // SOCIALIZE: start a new game night
        else if (choice == 4) { inSocial = true; sr = sw = 0; sMsg = ""; }

        // SLEEP
        else if (choice == 2) {
            doAction(s, 2);
            bar = DARKGREEN;
            message = "You had a good rest!";
            finishDay(s, day, message, 2);
        }

        // After day 15 the final exam starts (skipped after quitting or burnout)
        if (day > DAYS && !examDone && s.stress < 100) { inExam = examDone = true; eq = escore = 0; }

        // CHECK STUDY ANSWER
        if (answer != 0 && inStudy) {
            bool right = answer == quiz[sq[question]].correct;
            score += right;
            result = right ? "Correct!" : "Wrong!";
            // After two questions, apply study results
            if (++question == 2) {
                inStudy = false;
                prev[0] = sq[0]; prev[1] = sq[1];
                s.energy = keepInRange(s.energy - 20);
                s.knowledge = keepInRange(s.knowledge + score * 5);
                s.stress = keepInRange(s.stress + 5);
                message = TextFormat("Study finished! You scored %d out of 2.", score);
                bar = BLUE;
                finishDay(s, day, message, 1);
            }
        }
    }

    CloseWindow();
    return 0;
}