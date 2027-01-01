// save_values.c : Keeps the best score in a file

#include "examples.h"

#define FILE_NAME "best_score.txt"

static int LoadScore(void)
{
    int score = 0;
    FILE* file = fopen(FILE_NAME, "r");
    if (file)
    {
        if (fscanf(file, "%d", &score) != 1)
            score = 0;
        fclose(file);
    }
    return score;
}

static bool SaveScore(int score)
{
    FILE* file = fopen(FILE_NAME, "w");
    if (!file)
        return false;
    bool isSaved = fprintf(file, "%d\n", score) > 0;
    return fclose(file) == 0 && isSaved;
}

int main(void)
{
    if (!rlInitAppSimple(960, 540, "reylib core - save values", RLWF_RESIZABLE))
        return 1;

    int score = 0, best = LoadScore();
    const char* message = "";

    while (!rlWantExit())
    {
        rlBeginFrame();

        if (rlIsPhysicalKeyPressed(RLPK_R))
            score = exRandom(1000, 2000);
        if (rlIsPhysicalKeyPressed(RLPK_RETURN) && score > best)
        {
            message = SaveScore(score) ? "Saved" : "Could not write the file";
            best = score;
        }

        rlClearBackground(RAYWHITE);
        exDrawTextCentered(exText("Score: %d", score), 480, 160, 40, MAROON);
        exDrawTextCentered(exText("Best: %d", best), 480, 220, 40, BLACK);
        exDrawTextCentered("R gives a new score, Enter keeps it if it is better", 480, 320, 20, GRAY);
        exDrawTextCentered("Start the program again, and it is still there", 480, 350, 20, GRAY);
        rlDrawText(NULL, message, (RLPoint2F){ 20, 500 }, 20, LIME);

        rlEndFrame();
    }

    rlShutdown();
    return 0;
}
