#!/bin/bash

APP_NAME=$1

if [ -z "$APP_NAME" ]; then
    exit 1
fi

case "$(uname -s)" in
    Linux*)
        if [ "$XDG_SESSION_TYPE" == "wayland" ]; then
            # Sway/Wayland: Search the tree for an app_id or name matching the argument
            swaymsg -t get_tree | jq -r --arg APP "$APP_NAME" \
                '.. | select(((.name? // .app_id? // "") | tostring) | test($APP; "i"))  | .rect | "\(.x) \(.y) \(.width) \(.height)"' | head -n 1
        else
            # X11: Find Window ID by name, then get geometry
            WID=$(xdotool search --name "$APP_NAME" | head -n 1)
            if [ -n "$WID" ]; then
                xwininfo -id "$WID" | awk '/Absolute/ {print $4}' | tr '\n' ' ' && echo ""
            fi
        fi
        ;;
    Darwin*)
        # macOS: Use AppleScript to find the process by name
        osascript -e "tell application \"System Events\" to get position of window 1 of (first process whose name contains \"$APP_NAME\")"
        ;;
    MINGW*|MSYS*|CYGWIN*)
        # Windows: Use PowerShell to find the process and call GetWindowRect
        powershell.exe -Command "
            Add-Type '
            using System;
            using System.Runtime.InteropServices;
            public class Win32 {
                [DllImport(\"user32.dll\")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);
                public struct RECT { public int Left, Top, Right, Bottom; }
            }';
            \$proc = Get-Process | Where-Object { \$_.ProcessName -match '$APP_NAME' -or \$_.MainWindowTitle -match '$APP_NAME' } | Select-Object -First 1;
            if (\$proc) {
                \$rect = New-Object Win32+RECT;
                [Win32]::GetWindowRect(\$proc.MainWindowHandle, [ref]\$rect);
                Write-Output \"Left: \$(\$rect.Left), Top: \$(\$rect.Top), Right: \$(\$rect.Right), Bottom: \$(\$rect.Bottom)\"
            }"
        ;;
esac