// text_file.c : Shows a text file, which can be given on the command line

#include "examples.h"

#define MAX_LINES 2000

// Returns the whole file with a 0 at the end. Free it with rlMemFree.
static char* LoadText(const char* path)
{
    FILE* file = fopen(path, "rb");
    if (!file)
        return NULL;
    char* text = NULL;
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);
    if (size >= 0 && (text = (char*)rlMemAlloc((size_t)size + 1)) != NULL)
        text[fread(text, 1, (size_t)size, file)] = 0;
    fclose(file);
    return text;
}

int main(int argc, char** argv)
{
    const char* path = argc > 1 ? argv[1] : "text_file_sample.txt";
    if (argc < 2)
    {
        FILE* file = fopen(path, "w");
        for (int i = 1; file && i <= 100; i++)
            fprintf(file, "%3d  %.*s\n", i, 10 + i * 7 % 50, "This is a line in a file that the example wrote for itself.........");
        if (file)
            fclose(file);
    }

    if (!rlInitAppSimple(960, 540, "reylib core - text file", RLWF_RESIZABLE))
        return 1;

    static char* lines[MAX_LINES];
    int count = 0;
    char* text = LoadText(path);
    for (char* line = text; line && *line && count < MAX_LINES;)
    {
        lines[count++] = line;
        line += strcspn(line, "\r\n");
        if (*line == '\r')
            *line++ = 0;
        if (*line == '\n')
            *line++ = 0;
    }
    float scroll = 0;

    while (!rlWantExit())
    {
        rlBeginFrame();

        float visible = floorf((rlGetWindowSize().Y - 70) / 24);
        scroll += -rlGetMouseWheelMove().Y * 3 + rlIsPhysicalKeyRepeated(RLPK_DOWN) + rlIsPhysicalKeyPressed(RLPK_DOWN) - rlIsPhysicalKeyRepeated(RLPK_UP) - rlIsPhysicalKeyPressed(RLPK_UP);
        scroll = rlClamp(scroll, 0, fmaxf(count - visible, 0));

        rlClearBackground(RAYWHITE);
        rlDrawRectangle((RLRectangle2F){ 0, 0, rlGetWindowSize().X, 40 }, BEIGE);
        rlDrawText(NULL, text ? exText("%s, %d lines", path, count) : exText("%s can not be read", path), (RLPoint2F){ 20, 10 }, 20, DARKBROWN);
        for (int i = (int)scroll; i < count && i < (int)scroll + (int)visible; i++)
            rlDrawText(NULL, lines[i], (RLPoint2F){ 20, 55.0f + (i - (int)scroll) * 24 }, 20, DARKGRAY);
        if (count > visible)
            rlDrawRectangle((RLRectangle2F){ rlGetWindowSize().X - 10, 40 + (rlGetWindowSize().Y - 40) * scroll / count, 10, (rlGetWindowSize().Y - 40) * visible / count }, GRAY);

        rlEndFrame();
    }

    rlMemFree(text);
    rlShutdown();
    return 0;
}
