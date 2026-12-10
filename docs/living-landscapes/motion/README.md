# Rainward slow traversal

Actual shared C++ Game frames at native 320×240, captured after two 17ms ordinary input updates per frame and encoded at 500/17 frames/s. The video follows simulation time. It does not measure host throughput, SPI transfer or physical CYD FPS.

The unchanged v3 ordinary-input completion journal starts evaluation; normal menus begin and complete Rainward, select gentle walking and calm motion, then return to camp for each clip. Crown follows the upper pressure path; Willow follows the lower garden path. Each clip ends with a one-second stationary observation. Hints-off/on pairs use the same movement driver and visible settings. No position or progression injection is used.

CSV files retain every sampled pose, heading, route, elapsed simulation time and source RGB565 hash. VP8 is a delivery encoding, so encoded pixels are not the renderer's exact RGB565 output. The receipt binds raw RGB24 hashes, source inputs and each delivered clip.
