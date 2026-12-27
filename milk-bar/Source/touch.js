// CC MILK-BAR - invisible layer over the display, passes the mouse on to map.js. Runs in jsui.
autowatch = 0; inlets = 1; outlets = 1;
mgraphics.init(); mgraphics.relative_coords = 0; mgraphics.autofill = 0;
var OX = @CX0@, OY = 11;
function paint() {}
function onclick(x, y) { outlet(0, "down", x + OX, y + OY); }
function ondrag(x, y, button, cmd, shift) { outlet(0, button ? "move" : "up", x + OX, y + OY, shift ? 1 : 0); }
function ondblclick(x, y) { outlet(0, "twice", x + OX, y + OY); }
