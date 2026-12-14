-- Soundly: keep the control panel as a centered floating window.
-- Add this rule to ~/.config/hypr/hyprland.lua or your loaded window-rules module.
hl.window_rule({
    name = "soundly-floating-window",
    match = { class = "^soundly$" },
    float = true,
    size = { 476, 660 },
    center = true,
    fullscreen_state = "0 0",
    suppress_event = "maximize",
})
