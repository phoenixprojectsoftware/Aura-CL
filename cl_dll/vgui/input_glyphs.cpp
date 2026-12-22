/****
*
* Copyright (c) 2021-2026 The Phoenix Project Software. Some Rights Reserved.
*
* AURA
*
* Controller Input Glyphs
*
*
****/

#include <cstdio>
#include <cstring>

#include "../hud.h"
#include "../cl_util.h"

#include "input_glyphs.h"

namespace
{
    struct InputBindingName
    {
        const char* binding;
        const char* displayName;
        bool controller;
    };

    static const InputBindingName g_BindingNames[] =
    {
        // Keyboard
        { "SPACE",       "Space",            false },
        { "ENTER",       "Enter",            false },
        { "ESCAPE",      "Esc",              false },
        { "SHIFT",       "Shift",            false },
        { "CTRL",        "Ctrl",             false },
        { "ALT",         "Alt",              false },
        { "TAB",         "Tab",              false },
        { "BACKSPACE",   "Backspace",        false },

        { "UPARROW",     "Up Arrow",         false },
        { "DOWNARROW",   "Down Arrow",       false },
        { "LEFTARROW",   "Left Arrow",       false },
        { "RIGHTARROW",  "Right Arrow",      false },

        // Mouse
        { "MOUSE1",      "Left Mouse",       false },
        { "MOUSE2",      "Right Mouse",      false },
        { "MOUSE3",      "Middle Mouse",     false },
        { "MOUSE4",      "Mouse 4",          false },
        { "MOUSE5",      "Mouse 5",          false },
        { "MWHEELUP",    "Mouse Wheel Up",   false },
        { "MWHEELDOWN",  "Mouse Wheel Down", false },

        // Controller face buttons
        { "JOY1",        "A",                true },
        { "JOY2",        "B",                true },
        { "JOY3",        "X",                true },
        { "JOY4",        "Y",                true },

        // SDL controller auxiliary buttons
        { "AUX5",        "Back",             true },
        { "AUX6",        "Guide",            true },
        { "AUX7",        "Start",            true },
        { "AUX8",        "LS",               true },
        { "AUX9",        "RS",               true },
        { "AUX10",       "LB",               true },
        { "AUX11",       "RB",               true },
        { "AUX12",       "D-Pad Up",         true },
        { "AUX13",       "D-Pad Down",       true },
        { "AUX14",       "D-Pad Left",       true },
        { "AUX15",       "D-Pad Right",      true }
    };

    const InputBindingName* FindBindingName(
        const char* binding)
    {
        if (!binding || !binding[0])
            return nullptr;

        for (const auto& entry : g_BindingNames)
        {
            if (_stricmp(binding, entry.binding) == 0)
                return &entry;
        }

        return nullptr;
    }
}

namespace AuraInput
{
    const char* GetBinding(const char* command)
    {
        if (!command || !command[0])
            return nullptr;

        if (!gEngfuncs.Key_LookupBinding)
            return nullptr;

        const char* binding =
            gEngfuncs.Key_LookupBinding(command);

        if (!binding || !binding[0])
            return nullptr;

        return binding;
    }

    const char* GetDisplayName(const char* binding)
    {
        if (!binding || !binding[0])
            return "Unbound";

        const InputBindingName* entry =
            FindBindingName(binding);

        if (entry)
            return entry->displayName;

        // Preserve ordinary keys such as F1, F2,
        // letters, numbers and unknown bindings.
        return binding;
    }

    bool GetBindingDisplayName(
        const char* command,
        char* buffer,
        int bufferSize)
    {
        if (!buffer || bufferSize <= 0)
            return false;

        const char* binding = GetBinding(command);

        snprintf(
            buffer,
            bufferSize,
            "%s",
            GetDisplayName(binding));

        buffer[bufferSize - 1] = '\0';

        return binding != nullptr;
    }

    bool IsControllerBinding(const char* binding)
    {
        const InputBindingName* entry =
            FindBindingName(binding);

        return entry && entry->controller;
    }
}

static void AuraInput_Debug()
{
    if (gEngfuncs.Cmd_Argc() < 2)
    {
        gEngfuncs.Con_Printf("Usage: aura_input_debug <command>\n");
        return;
    }

    const char* command = gEngfuncs.Cmd_Argv(1);

    const char* binding = AuraInput::GetBinding(command);

    char displayName[128];

    const bool bound = AuraInput::GetBindingDisplayName(command, displayName, sizeof(displayName));

    const bool controller = AuraInput::IsControllerBinding(binding);

    gEngfuncs.Con_Printf("\n[AuraInput] Binding information\n");
    gEngfuncs.Con_Printf(" Command: %s\n", command);
    gEngfuncs.Con_Printf(" Bound: %s\n", bound ? "Yes" : "No");
    gEngfuncs.Con_Printf(" Raw binding: %s\n", binding ? binding : "(none)");
    gEngfuncs.Con_Printf(" Input type: %s\n", !bound ? "Unbound" : controller ? "Controller" : "KB/M");
    gEngfuncs.Con_Printf("\n");
}

void AuraInput::Init()
{
    gEngfuncs.pfnAddCommand("aura_input_debug", AuraInput_Debug);
}
