#pragma once

/* The side of the map that the rotated city view shows at the top; the view
   turns in steps of two, as do the eight walker directions. */
typedef enum MapOrientation {
    OrientationTop = 0,
    OrientationRight = 2,
    OrientationBottom = 4,
    OrientationLeft = 6
} MapOrientation;
