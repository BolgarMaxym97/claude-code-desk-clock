// Season background for the clock stage (board "Pack3" 82-85): calm when the mascot rests, a little motion
// only while it plays an action. Colours: fixed slots + S_F (green, reserved in every palette).
#include <math.h>
#include "scene.h"
// Coordinates are screen px; the clock shows x 43..195 of the stage (it is drawn 1.2x larger and cropped).

void seasonLayer(Canvas &c, int month, uint32_t t, bool moving) {
    if (month >= 9 && month <= 11) {  // autumn: leaf pile, a few falling leaves
        const uint8_t L[3] = {S_BODY, S_HATR, S_LID};
        for (int i = 0; i < 10; i++) R(c, 47 + i * 15, 144 + (i % 2), 8, 4, L[i % 3], 2);
        if (moving)
            for (int i = 0; i < 3; i++)
                R(c, 52 + (i * 61) % 130 + 6 * sinf((t + i * 5) / 4.0f), 80 + (t * (1 + i % 2) + i * 23) % 60, 5, 4, L[i], 2);
    } else if (month >= 3 && month <= 5) {  // spring: flowers along the bottom, a drifting petal
        for (int i = 0; i < 8; i++) {
            R(c, 52 + i * 20, 138, 2, 9, S_F);
            R(c, 50 + i * 20, 134, 6, 4, i % 2 ? S_HATR : S_HATW, 2);
        }
        if (moving) R(c, 190 - (t * 2) % 144, 92 + 8 * sinf(t / 5.0f), 3, 2, S_HATW);
    } else if (month >= 6 && month <= 8) {  // summer: grass tufts, small sun, a butterfly
        for (int i = 0; i < 12; i++) R(c, 48 + i * 13, 142 + (i % 3), 3, 7, S_F);
        R(c, 180, 84, 10, 10, S_INK, 5);
        if (moving) {
            float bx = 110 + 55 * sinf(t / 9.0f), by = 98 + 6 * sinf(t / 4.0f);
            int w = (t % 2) ? 5 : 2;
            R(c, bx - w, by, w, 5, S_HATW, 2);
            R(c, bx + 2, by, w, 5, S_HATW, 2);
        }
    } else {  // winter (outside the New Year season, which has its own snow): drift, two snowy firs, a few flakes
        const int D[5][4] = {{40, 140, 34, 10}, {66, 142, 40, 8}, {98, 141, 46, 9}, {136, 142, 36, 8}, {160, 139, 40, 11}};
        for (auto &d : D) R(c, d[0], d[1], d[2], d[3], S_HATW, 5);
        // No garland: the lit tree belongs to the New Year scenery. c = snow cap, g = needles, t = trunk.
        static const char *const FIR[] = {"....c....", "...cgc...", "..ggggg..", "...cgc...", "..cgggc..", ".ggggggg.",
                                          "..cgggc..", ".cgggggc.", "ggggggggg", "....t....", "....t...."};
        const int FX[2] = {47, 167}, FY[2] = {104, 110};
        for (int f = 0; f < 2; f++)
            for (int r = 0; r < 11; r++)
                for (int k = 0; FIR[r][k]; k++) {
                    char ch = FIR[r][k];
                    if (ch != '.') R(c, FX[f] + 3 * k, FY[f] + 3 * r, 3, 3, ch == 'g' ? S_F : ch == 'c' ? S_HATW : S_LID);
                }
        if (moving)
            for (int i = 0; i < 4; i++) {
                int x = 48 + (i * 37) % 144 + int(lroundf(3 * sinf((t + i * 9) / 7.0f)));
                int y = 80 + int((t * (1 + i % 2) / 2 + i * 23) % 58);
                if (i % 3 == 0) {  // a small plus reads as a flake after the 1.2x scale; plain dots do not
                    R(c, x, y + 1, 3, 1, S_HATW);
                    R(c, x + 1, y, 1, 3, S_HATW);
                } else R(c, x, y, 2, 2, S_HATW);
            }
    }
}
