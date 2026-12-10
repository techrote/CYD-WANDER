# Rainward Commons — matched native views

Actual C++ renderer at 320×240, identical poses/seeds/quality, calm mode, no HUD. These are rendering fixtures; ordinary-input gameplay is documented separately.

Columns: HOLD/BASIN unrepaired; MILL/RETURN unrepaired; GARDENS/TERRACES unrepaired; HOLD/BASIN with both repairs retained. Rows are fixed viewpoints. Individual c1 images show MILL/BASIN, the intentionally disconnected water state. `world-manifest.csv` records pose, controls, repair mask, RGB565 hash and changed pixel count against HOLD.

The source receipt binds every relevant input and output. Neither host rendering nor joined-worker equality establishes physical LCD timing or touchscreen acceptance.
