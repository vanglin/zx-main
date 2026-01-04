var light_color = {
    "primary": "#3498db",
    "secondary": "#2ecc71",
    "background": "#ecf0f1",
    "text": "#2c3e50",
}

var dark_color = {
    "primary": "#2c3e50",
    "secondary": "#27ae60",
    "background": "#34495e",
    "text": "#ecf0f1",
}

// Global theme mode: "light" or "dark"
var themeMode = "light";

function setTheme(mode) {
    themeMode = mode;
}

function getThemeColor() {
    if (themeMode === "light") {
        return light_color;
    } else if (themeMode === "dark") {
        return dark_color;
    }
    return light_color;
}
