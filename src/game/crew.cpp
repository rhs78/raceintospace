/*
    Copyright (C) 2005 Michael K. McCarty & Fritz Bronner

    This program is free software; you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation; either version 2 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program; if not, write to the Free Software
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

// This file handles choosing type of spacecraft (if applicable) and crew(s) to man it (if applicable)

#include "crew.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <string>

#include "display/graphics.h"

#include "ast0.h"
#include "astros.h"
#include "Buzz_inc.h"
#include "draw.h"
#include "game_main.h"
#include "gr.h"
#include "hardware.h"
#include "logging.h"
#include "mission_util.h"
#include "options.h"  //No Capsule Training, Nikakd, 10/8/10 - Also No requirement to assign Backup crews -Leon
#include "pace.h"
#include "place.h"
#include "program_pager.h"
#include "start.h"
#include "state_utils.h"

int AsnCrew(char plr, int missionCode, char pad, char part);
void FutFltsTxt(char nw, char col);
void FutSt(char plr, int pr, int p, int b);
void FutSt2(int num, int type);
void FutAstList(char plr, int missionCode, char men,
                int M1, int M2, int M3, int M4);
int HardRequest(char plr, char mode, char mis, char pad);
int SecondHard(char plr, char mode, char mis, char pad);

/* Assign the hardware for a planned mission in the Future Missions screen.
 *
 * This selects any relevant capsule/minishuttle and assigns the crew(s)
 * for any manned launches.
 *
 * Mission types are
 * 0: An unmanned mission
 * 1: A single pad unmanned mission with capsule/minishuttle
 * 2: A single pad manned mission
 * 3: A joint mission with a single manned launch
 * 4: A joint mission with two manned launches
 * 5: A joint mission with an unmanned capsule/minishuttle
 *
 * \param plr  The player country (0 for the USA, 1 for the USSR).
 * \param pad  The launch pad (0, 1, or 2) that the first part of
 *     the mission is assigned to.
 * \param misType  The mission ID per the MissionValues enum.
 * \param newType  The type of mission as described in the notes.
 * \return  0 if hardware was not assigned, 1 if successful.
 */
int HardCrewAssign(char plr, char pad, int misType, char newType)
{
    int M = 0;

    if (newType <= 2) {
        Data->P[plr].Future[pad].Joint = 0;
    } else {
        Data->P[plr].Future[pad].Joint = 1;
    }

    switch (newType) {
    case 0:  // Probe
        return 1;

    case 1:  // Unmanned capsule/minishuttle single launch
        return HardRequest(plr, 0, misType, pad) != 0;

    case 2:  // Manned single launch
        if (SecondHard(plr, 0, misType, pad) == 0) {
            return 0;
        }
        return AsnCrew(plr, misType, pad, 0) != 0;

    case 3:  // A joint mission with a single manned launch
        M = SecondHard(plr, 1, misType, pad);
        Data->P[plr].Future[pad].part = 0;
        Data->P[plr].Future[pad].Joint = 1;
        Data->P[plr].Future[pad].MissionCode = misType;

        if (M != 0) {
            M = AsnCrew(plr, misType, pad + 1, 1);
        } else {
            return 0;
        }

        Data->P[plr].Future[pad + 1].Joint = 1;
        Data->P[plr].Future[pad + 1].part = 1;
        Data->P[plr].Future[pad + 1].MissionCode = misType;

        if (M == 0) {
            return 0;
        } else {
            return 1;
        }

    case 4:  // A joint mission with two manned launches
        M = SecondHard(plr, 0, misType, pad);
        {
            // scope block to avoid initialization skipped by 'case' label error"
            display::LegacySurface local3(171, 188);
            local3.copyFrom(display::graphics.legacyScreen(), 74, 3, 244, 190);

            if (M != 0) {
                M = AsnCrew(plr, misType, pad, 0);
            } else {
                return 0;
            }

            Data->P[plr].Future[pad].part = 0;
            Data->P[plr].Future[pad].Joint = 1;
            Data->P[plr].Future[pad].MissionCode = misType;

            local3.copyTo(display::graphics.legacyScreen(), 74, 3);
        }

        if (M != 0) {
            M = SecondHard(plr, 1, misType, pad);
        } else {
            return 0;
        }

        if (M != 0) {
            M = AsnCrew(plr, misType, pad + 1, 1);
        } else {
            return 0;
        }

        Data->P[plr].Future[pad + 1].Joint = 1;
        Data->P[plr].Future[pad + 1].part = 1;
        Data->P[plr].Future[pad + 1].MissionCode = misType;

        if (M == 0) {
            return 0;
        } else {
            return 1;
        }

    case 5:  // A joint mission with an unmanned capsule/minishuttle
        M = SecondHard(plr, 0, misType, pad + 1);
        Data->P[plr].Future[pad].part = 0;
        Data->P[plr].Future[pad].MissionCode = misType;
        Data->P[plr].Future[pad].Joint = 1;
        Data->P[plr].Future[pad + 1].Joint = 1;
        Data->P[plr].Future[pad + 1].part = 1;
        Data->P[plr].Future[pad + 1].MissionCode = misType;
        Data->P[plr].Future[pad + 1].Men = 0;

        if (M == 0) {
            return 0;
        } else {
            return 1;
        }

    default:
        break;
    }

    return M;  // all the proper hardware and crews have been assigned
}


/* Clear all mission data and unassign crew for the Future mission
 * on the given pad.
 *
 * Both sections of a Joint mission are cleared, given either pad.
 *
 * \param plr  The player index in Data.
 * \param pad  The pad index for the Future mission.
 */
void ClrFut(char plr, char pad)
{
    auto& launch = Data->P[plr].Future[pad];
    ClearFutureCrew(plr, pad, CREW_ALL);

    if (launch.Joint == 1) {
        char part = launch.part;
        char jointPad = (part == 0) ? pad + 1 : pad - 1;
        auto& other_launch = Data->P[plr].Future[jointPad];

        // if (! other_launch.Joint ||
        //     other_launch.Joint == part) {
        // }

        ClearFutureCrew(plr, jointPad, CREW_ALL);

        other_launch.part = 0;
        other_launch.Prog = 0;
        other_launch.Duration = 0;
        other_launch.Joint = 0;
        other_launch.Men = 0;
        other_launch.Template = 0;
        other_launch.MissionCode = Mission_None;
    }

    launch.part = 0;
    launch.Prog = 0;
    launch.Men = 0;
    launch.Duration = 0;
    launch.Joint = 0;
    launch.Template = 0;
    launch.MissionCode = Mission_None;
}

/* Create an interface and select a Primary and/or Secondary flight crew
 * for a future mission.
 *
 * \param plr   The player scheduling the mission (0 for USA, 1 for USSR).
 * \param missionCode  The type of mission being launched.
 * \param pad   The mission launch pad (0, 1, or 2).
 * \param part  0 if the Primary crew, 1 if the Secondary.
 * \return  0 if no crew assigned, 1 if successfully chosen.
 */
int AsnCrew(char plr, int missionCode, char pad, char part)
{
    std::string oldKeyHelpText = keyHelpText;
    keyHelpText = "k200";

    // Any existing astronauts *were* unassigned here. However...
    // since preceding call to SecondHard sets Men, Prog fields,
    // any previous astronaut crews can't be unassigned - the
    // Men & Prog fields may be different from when they were assigned.
    if (Data->P[plr].Future[pad].PCrew > 0 ||
        Data->P[plr].Future[pad].BCrew > 0) {
        CAT_ERROR(future, "AsnCrew(plr = %d, pad = %d, part = %d) "
                "is setting new crew before old crew PCrew = %d, "
                "BCrew = %d has been unassigned",
                plr, pad, part, Data->P[plr].Future[pad].PCrew,
                Data->P[plr].Future[pad].BCrew);
    }

    int prg = Data->P[plr].Future[pad].Prog;
    int count = AvailableCrewsCount(plr, prg);

    if (count < 2 && !options.feat_no_backup) {
        keyHelpText = oldKeyHelpText;
        Help("i107");
        return 0;
    } else if (count < 1 && options.feat_no_backup) {
        keyHelpText = oldKeyHelpText;
        Help("i099");
        return 0;
    }

    ShBox(74, 3, 244, 190);
    IOBox(80, 102, 157, 116);
    IOBox(161, 102, 238, 116);  // primary,secondary
    IOBox(80, 7, 154, 21);
    IOBox(164, 7, 238, 21);  // assign,cancel
    InBox(80, 36, 238, 99);  // center screen
    fill_rectangle(81, 37, 237, 98, 7 + 3 * plr);
    ShBox(80, 24, 238, 33);

    for (int i = 0; i < 4; i++) {
        IOBox(78, 121 + 16 * i, 156, 139 + 16 * i);
        FutFltsTxt(i, 1);
    }

    for (int i = 0; i < 4; i++) {
        IOBox(162, 121 + 16 * i, 240, 139 + 16 * i);
        FutFltsTxt(i + 4, 1);
    }

    FutSt(plr, prg, -1, -1);

    display::graphics.setForegroundColor(1);
    draw_string(100, 16, "CANCEL");
    draw_string_keyhint(185, 16, "ASSIGN", 'A', 9);
    draw_string_keyhint(86, 111, "MAKE PRIMARY", 'P', 9);
    draw_string_keyhint(169, 111, "MAKE BACKUP", 'B', 9);

    display::graphics.setForegroundColor(11);
    if (part == 0) {
        draw_string(106, 30, "SELECT PRIMARY CREW"); // todo StringAlign
    } else {
        draw_string(100, 30, "SELECT SECONDARY CREW");
    }

    display::graphics.setForegroundColor(1);  // reset the color

    WaitForMouseUp();

    int grp = -1;
    int men = Data->P[plr].Future[pad].Men;
    int prime = -1;
    int back = -1;
    while (1) {
        key = 0;
        GetMouse();

        for (int i = 0; i < MAX_CREWS_IN_PROGRAM; i++) {  // Flight Crew Settings
            if (Data->P[plr].Crew[prg][i][0] == 0 
                || (options.feat_no_cTraining == 0 
                    && Data->P[plr].Pool[Data->P[plr].Crew[prg][i][0] - 1].Moved == 0) //No Capsule Training, Nikakd, 10/8/10
                || Data->P[plr].Pool[Data->P[plr].Crew[prg][i][0] - 1].Prime > 0) {
                continue;
            }
            if (grp == i) continue;

            int column = i/4;
            int row = i%4;

            bool yes = false;
            if (mousebuttons != 0
                && x >=  80+84*column && y >= 123 + row * 16 
                && x <= 154+84*column && y <= 137 + row * 16 ) {
                yes = true;
            } else if (key == '1' + i) {
                yes = true;
            }
            if (!yes) continue;
            
            if (grp != -1) {
                int grp_column = grp/4;
                int grp_row = grp%4;
                OutBox(80+84*grp_column, 123+grp_row * 16, 154+84*grp_column, 137+grp_row * 16);
            }

            InBox(80+84*column, 123+row*16, 154+84*column, 137+row*16);

            grp = i;
            FutAstList(plr, missionCode, men,
                       Data->P[plr].Crew[prg][grp][0],
                       Data->P[plr].Crew[prg][grp][1],
                       Data->P[plr].Crew[prg][grp][2],
                       Data->P[plr].Crew[prg][grp][3]);

            WaitForMouseUp();
        }

        if ((x >= 166 && y >= 9 && x <= 236 && y <= 19 && mousebuttons > 0) 
             || key == K_ENTER 
             || key == 'A') {
            // Assign
            if (prime == -1) continue;
            if (back == -1 && !options.feat_no_backup) continue;

            InBox(166, 9, 236, 19);

            for (int i = 0; i < men; i++) {
                Data->P[plr].Pool[Data->P[plr].Crew[prg][prime][i] - 1].Prime = 4;
            }

            Data->P[plr].Future[pad].PCrew = prime + 1;
            Data->P[plr].Future[pad].BCrew = back + 1;

            for (int i = 0; i < men; i++) {
                Data->P[plr].Pool[Data->P[plr].Crew[prg][back][i] - 1].Prime = 2;
            }

            WaitForMouseUp();

            if (key > 0) {
                delay(150);
            }

            keyHelpText = oldKeyHelpText;
            return 1;
        } else if ((x >= 82 && y >= 9 && x <= 152 && y <= 19 && mousebuttons != 0) || key == K_ESCAPE) {
            InBox(82, 9, 152, 19);
            WaitForMouseUp();

            if (key > 0) {
                delay(150);
            }

            ClrFut(plr, pad);
            keyHelpText = oldKeyHelpText;
            return 0;  // Abort - Redo Mission
        } else if (((x >= 82 && y >= 104 && x <= 155 && y <= 114 && mousebuttons > 0) 
                    || key == 'P') 
                   && prime != grp 
                   && back != grp 
                   && grp != -1) {
            InBox(82, 104, 155, 114);
            prime = grp;
            FutSt(plr, prg, prime, back);
            WaitForMouseUp();

            if (key > 0) {
                delay(110);
            }

            OutBox(82, 104, 155, 114);
        } // End Primary Set
        else if (((x >= 163 && y >= 104 && x <= 236 && y <= 114 && mousebuttons > 0) 
                  || key == 'B')
                 && prime != grp 
                 && back != grp 
                 && grp != -1) {
            InBox(163, 104, 236, 114);
            back = grp;
            FutSt(plr, prg, prime, back);
            WaitForMouseUp();
            OutBox(163, 104, 236, 114);

            if (key > 0) {
                delay(110);
            }
        }  // End Backup Set
    }  // end while
}


void FutFltsTxt(char nw, char col)
{
    display::graphics.setForegroundColor(col);

    int row = nw/4;
    int column = nw%4;
    draw_string(83+84*row, 129 + column * 16, "FLT. CREW ");
    draw_string(0, 0, RomanNumeral(nw+1).c_str());
}

void FutSt(char plr, int pr, int p, int b)
{
    for (int i = 0; i < MAX_CREWS_IN_PROGRAM; i++) {
        if (i == p) {
            FutSt2(i, 3);
        }

        if (i == b) {
            FutSt2(i, 4);
        }

        if (i != p && i != b) {
            if (Data->P[plr].Crew[pr][i][0] == 0) {
                FutSt2(i, 2);
            } else if (Data->P[plr].Pool[Data->P[plr].Crew[pr][i][0] - 1].Prime > 0) {
                FutSt2(i, 5);
            } else if (Data->P[plr].Pool[Data->P[plr].Crew[pr][i][0] - 1].Moved == 0) {
                FutSt2(i, 1);
            } else {
                FutSt2(i, 0);
            }
        }
    }
}

void FutSt2(int num, int type)
{
    int temp = 0;

    if (num < 4) {
        fill_rectangle(84, 130 + num * 16, 151, 136 + num * 16, 3);
        grMoveTo(84, 135 + num * 16);
    } else {
        temp = num - 4;
        fill_rectangle(168, 130 + temp * 16, 235, 136 + temp * 16, 3);
        grMoveTo(168, 135 + temp * 16);
    }

    switch (type) {
    case 0:
        display::graphics.setForegroundColor(6);
        draw_string(0, 0, "UNASSIGNED");
        break;

    case 1:
        display::graphics.setForegroundColor(8);

        if (options.feat_no_cTraining > 0) {
            display::graphics.setForegroundColor(12);
        }

        draw_string(0, 0, "TRAINING");
        break;

    case 2:
        display::graphics.setForegroundColor(9);
        draw_string(0, 0, "VACANT");
        break;

    case 3:
        display::graphics.setForegroundColor(11);
        draw_string(0, 0, "PRIMARY");
        break;

    case 4:
        display::graphics.setForegroundColor(11);
        draw_string(0, 0, "BACKUP");
        break;

    case 5:
        display::graphics.setForegroundColor(10);
        draw_string(0, 0, "ASSIGNED");
        break;
    }
}

void FutAstList(char plr, int missionCode, char men,
                int M1, int M2, int M3, int M4)
{
    int m[4] = { M1, M2, M3, M4 };

    assert(men <= 4);

    fill_rectangle(82, 38, 236, 97, 7 + plr * 3); // center screen
    display::graphics.setForegroundColor(1);

    for (int i = 0; i < men; i++) {
        if (m[i] <= 0) continue;
        auto& spaceman = Data->P[plr].Pool[m[i] - 1];
        
        // Set color back to white in case ENs are set to yellow
        display::graphics.setForegroundColor(1);

        if (spaceman.Sex == 1) {
            // Print name in blue if 'naut is female
            display::graphics.setForegroundColor(5);
        }

        if (spaceman.RetirementDelay > 0) {
            // Print name in gray if 'naut has announced retirement
            // (black doesn't show well here) -Leon
            display::graphics.setForegroundColor(3);
        }

        draw_string(100, 44 + i * 14, spaceman.Name);
        display::graphics.setForegroundColor(3);

        if (spaceman.Missions > 0) {
            draw_string(0, 0, " (");
            draw_number(0, 0, spaceman.Missions);
            draw_string(0, 0, ")");
        }

        display::graphics.setForegroundColor(1);
        fill_rectangle(87, 39 + i * 14, 94, 39 + i * 14, 2);  // Top
        fill_rectangle(87, 39 + i * 14, 87, 44 + i * 14, 2);  // Left
        fill_rectangle(87, 45 + i * 14, 94, 45 + i * 14, 3);  // Bottom
        fill_rectangle(95, 39 + i * 14, 95, 45 + i * 14, 3);  // Right

        int color = MoodColor(spaceman.Mood);
        fill_rectangle(88, 40 + i * 14, 94, 44 + i * 14, color);

        //87 - 169
        if (i == 0) {
            // Highlight CA for Command Pilot
            display::graphics.setForegroundColor(11);
        }


        draw_string(87, 51 + i * 14, "CA:");

        int xloc;
        if (spaceman.Cap == 1) {
            xloc = 102;
        } else {
            xloc = 101;
        }

        draw_number(xloc, 51 + i * 14, spaceman.Cap);
        display::graphics.setForegroundColor(1);

        // Highlight LM for LM Pilot, if the mission involves
        // LM skill.
        if (i == 1 && men > 1 && IsLM(missionCode)) {
            display::graphics.setForegroundColor(11);
        }

        draw_string(113, 51 + i * 14, "LM:");

        if (spaceman.LM == 1) {
            xloc = 128;
        } else {
            xloc = 127;
        }

        draw_number(xloc, 51 + i * 14, spaceman.LM);
        display::graphics.setForegroundColor(1);

        // Highlight EVA for EVA Specialist, if the mission...
        if (men == 1 || ((men == 2 || men == 3) && i == 1) ||
            (men == 4 && i > 1)) {
            if (IsEVA(missionCode)) {
                // ...will include an EVA...
                display::graphics.setForegroundColor(11);
            } else if (IsLM(missionCode)) {
                // ... or might include an emergency EVA
                display::graphics.setForegroundColor(15);
            }
        }

        draw_string(139, 51 + i * 14, "EV:");

        if (spaceman.EVA == 1) {
            xloc = 154;
        } else {
            xloc = 153;
        }

        draw_number(xloc, 51 + i * 14, spaceman.EVA);

        // Highlight DO for Docking Specialist, if the mission
        // will include docking
        if (((men == 2 && i == 0) || (men == 3 && i == 2)) &&
            IsDocking(missionCode)) {
            display::graphics.setForegroundColor(11);
        } else {
            display::graphics.setForegroundColor(1);
        }

        draw_string(165, 51 + i * 14, "DO:");

        if (spaceman.Docking == 1) {
            xloc = 180;
        } else {
            xloc = 179;
        }

        draw_number(xloc, 51 + i * 14, spaceman.Docking);

        // Highlight EN skill for everyone on Duration missions,
        // unless EN is disabled (Classic behavior)
        if (IsDuration(missionCode) && options.feat_use_endurance) {
            display::graphics.setForegroundColor(11);
        } else {
            display::graphics.setForegroundColor(1);
        }

        draw_string(191, 51 + i * 14, "EN:");

        if (spaceman.Endurance == 1) {
            xloc = 206;
        } else {
            xloc = 205;
        }

        draw_number(xloc, 51 + i * 14, spaceman.Endurance);
    }
}


namespace
{

/** Frame and name position of a program button of the vehicle selection. */
struct SlotBox {
    int x1, y1, x2, y2;  // button frame
    int textX, textY;    // name
};

const SlotBox kSlots[5] = {
    {81, 100, 158, 114, 119, 109},
    {161, 100, 238, 114, 198, 109},
    {81, 117, 158, 131, 119, 126},
    {161, 117, 238, 131, 198, 126},
    {121, 134, 198, 148, 159, 143},
};

/** The page buttons beside the fifth program button, if paging is needed. */
const SlotBox kPageLeft = {81, 134, 118, 148, 0, 0};
const SlotBox kPageRight = {201, 134, 238, 148, 0, 0};


/**
 * Draw the vehicle selection dialog: mission, pad, the five program
 * buttons of the current page and, if the list of programs is longer than
 * the buttons, the page buttons.
 *
 * TODO: Parameter order differs from normal practice.
 *
 * \param mode 0 if the primary launch vehicle, 1 if the secondary.
 * \param pad  The launch pad for the flight, 0 for A, 1 for B, or 2 for C.
 * \param mis  The mission code, per the MissionValues enum.
 * \param plr  Player index, 0 for the USA, 1 for the USSR.
 */
void DrawHard(char mode, char pad, char mis, char plr,
              const ProgramPager& pager, const std::array<bool, 5>& enabled)
{
    auto& pData = Data->P[plr];
    ShBox(75, 43, 244, 173);
    InBox(81, 60, 238, 95);
    IOBox(81, 154, 238, 167);  // continue
    InBox(81, 47, 238, 56);
    fill_rectangle(82, 61, 237, 94, 6 + 3 * plr);
    display::graphics.setForegroundColor(11);

    if (mode == 0) {
        draw_string(99, 54, "SELECT PRIMARY VEHICLE");
    } else {
        draw_string(92, 54, "SELECT SECONDARY VEHICLE");
    }

    display::graphics.setForegroundColor(1);
    const mStr plan = GetMissionPlan(mis);
    draw_string(85, 70, (plan.Abbr).c_str());
//Missions(plr,85,70,mis,0);

    // Show duration level only on missions with a Duration step - Leon
    if (IsDuration(pData.Future[pad].MissionCode)) {
        int duration = pData.Future[pad].Duration;
        draw_string(0, 0, GetDurationParens(duration));
    }

    draw_string(85, 85, "PAD: ");  // Used to be followed by: "draw_number(0,0,pad+1);"--now shows PAD: A/B/C instead of 1/2/3 -Leon
    draw_character('A'+pad);

    for (int slot = 0; slot < 5; slot++) {
        const SlotBox& b = kSlots[slot];
        const int unit = pager.At(slot);

        if (unit >= 0) {
            char str[21];  // Make sure the capsule/shuttle name is centered
            snprintf(str, sizeof(str), "%s", pData.Manned[unit].Name);
            draw_string(b.textX, b.textY, str, ALIGN_CENTER);
        }

        if (!enabled[slot]) {
            InBox(b.x1, b.y1, b.x2, b.y2);
        } else {
            IOBox(b.x1, b.y1, b.x2, b.y2);
        }
    }

    if (pager.Needed()) {
        IOBox(kPageLeft.x1, kPageLeft.y1, kPageLeft.x2, kPageLeft.y2);
        IOBox(kPageRight.x1, kPageRight.y1, kPageRight.x2, kPageRight.y2);
        draw_left_arrow(kPageLeft.x1 + 3, kPageLeft.y1 + 4);
        draw_right_arrow(kPageRight.x1 + 3, kPageRight.y1 + 4);
    }

    draw_string(142, 162, "CANCEL");
}


/** Whether the mouse is pressed inside a button (2 pixels inside the frame). */
bool Pressed(const SlotBox& b)
{
    return mousebuttons != 0
           && x >= b.x1 + 2 && y >= b.y1 + 2 && x <= b.x2 - 2 && y <= b.y2 - 2;
}


/**
 * The interface to select one of the purchased crewed programs for a
 * mission.  The programs are the real capsule/minishuttle list of the
 * player, five per page.
 *
 * \param manned  true for a manned mission (checks that a program exists,
 *                sets Men), false for the unmanned use of a capsule.
 * \return  the program number (Manned index + 1) or 0 if cancelled.
 */
int SelectCapsule(char plr, char mode, char mis, char pad, bool manned)
{
    std::string oldKeyHelpText = keyHelpText;
    keyHelpText = "k201";

    ProgramPager pager(CrewedPrograms(plr), 5);
    auto& capsules = Data->P[plr].Manned;

    if (manned) {
        const int owned = std::count_if(capsules.begin(), capsules.end(),
        [](const Equipment& program) {
            return program.Num >= 0 && CrewSize(program) > 0;
        });

        if (owned == 0) {
            Help("i126");
            keyHelpText = oldKeyHelpText;
            return 0;
        }

        if (mode == 1) {
            pad++;    // if second part of Joint mission
        }
    }

    // Programs that are purchased and suitable for the mission.
    const std::vector<bool> suitable =
        CapsuleEligibility(plr, mis, Data->P[plr].Future[pad].Duration);

    auto selectable = [&](int unit) {
        return unit >= 0 && unit < int(capsules.size())
               && capsules[unit].Num >= 0
               && unit < int(suitable.size()) && suitable[unit];
    };

    auto enabledSlots = [&]() {
        std::array<bool, 5> enabled;

        for (int slot = 0; slot < 5; slot++) {
            enabled[slot] = selectable(pager.At(slot));
        }

        return enabled;
    };

    DrawHard(mode, pad, mis, plr, pager, enabledSlots());

    int chosen = -1;
    WaitForMouseUp();

    while (chosen < 0) {
        key = 0;
        GetMouse();

        if (mousebuttons == 0 && key == 0) {
            continue;
        }

        for (int slot = 0; slot < 5 && chosen < 0; slot++) {
            const SlotBox& b = kSlots[slot];
            const int unit = pager.At(slot);

            if (selectable(unit) && (Pressed(b) || key == '1' + slot)) {
                InBox(b.x1 + 2, b.y1 + 2, b.x2 - 2, b.y2 - 2);
                chosen = unit;
                WaitForMouseUp();
            } else if (unit >= 0 && unit < int(capsules.size())
                       && capsules[unit].Num >= 0
                       && IsAirLaunch(capsules[unit])
                       && (Pressed(b) || key == '1' + slot)) {
                // Explain why an airframe (X-15) cannot be chosen
                WaitForMouseUp();
                const char* why = nullptr;

                if (mis != Mission_HighAltitude) {
                    why = "HIGH-ALTITUDE FLIGHT ONLY";
                } else if (capsules[unit].Maintenance > 0) {
                    why = "IN MAINTENANCE THIS TURN";
                } else if (FlightsLeft(capsules[unit]) <= 0) {
                    why = "NO FLIGHTS LEFT";
                }

                if (why != nullptr) {
                    fill_rectangle(82, 87, 237, 94, 6 + 3 * plr);
                    display::graphics.setForegroundColor(11);
                    draw_string(85, 93, why);
                }
            }
        }

        if (chosen >= 0) {
            break;
        }

        if (pager.Needed() && (Pressed(kPageLeft) || key == LT_ARROW)) {
            WaitForMouseUp();
            pager.Turn(-1);
            DrawHard(mode, pad, mis, plr, pager, enabledSlots());
        } else if (pager.Needed()
                   && (Pressed(kPageRight) || key == RT_ARROW)) {
            WaitForMouseUp();
            pager.Turn(+1);
            DrawHard(mode, pad, mis, plr, pager, enabledSlots());
        } else if ((x >= 83 && y >= 156 && x <= 236 && y <= 165
                    && mousebuttons != 0) || key == K_ENTER
                   || key == K_ESCAPE) {
            InBox(83, 156, 236, 165);
            WaitForMouseUp();

            if (key > 0) {
                delay(150);
            }

            keyHelpText = oldKeyHelpText;
            return 0;  // Abort - Redo Mission
        }
    }

    const int program = chosen + 1;
    Data->P[plr].Future[pad].Prog = program;

    if (manned) {
        Data->P[plr].Future[pad].Men = CrewSize(capsules[chosen]);
    }

    keyHelpText = oldKeyHelpText;
    return program;
}

} // namespace


/* Select the capsule/minishuttle for use on a future unmanned mission.
 *
 * This creates an interface for selecting one of the manned capsule/
 * minishuttle programs, and returns the chosen program.
 *
 * This sets the Prog value for the player's Future mission at the
 * appropriate pad.
 *
 * \param plr  0 for the USA, 1 for the USSR.
 * \param mode 0 if the primary launch vehicle, 1 if the secondary.
 * \param mis  The mission code per the MissionValues enum.
 * \param pad  The pad the manned craft will launch from (0, 1, or 2).
 * \return  0 if no craft selected, else the program number (Manned
 *          index + 1).
 */
int HardRequest(char plr, char mode, char mis, char pad)
{
    return SelectCapsule(plr, mode, mis, pad, false);
}


/* Select the capsule/minishuttle for use on a future manned mission.
 *
 * This sets the Prog & Men values for the player's Future mission at
 * the appropriate pad.
 *
 * \param plr  0 for the USA, 1 for the USSR.
 * \param mode 0 if the primary launch vehicle, 1 if the secondary.
 * \param mis  The mission code per the MissionValues enum.
 * \param pad  The pad the manned craft will launch from (0, 1, or 2).
 * \return  0 if no craft selected, else the program number (Manned
 *          index + 1).
 */
int SecondHard(char plr, char mode, char mis, char pad)
{
    return SelectCapsule(plr, mode, mis, pad, true);
}


// EOF
