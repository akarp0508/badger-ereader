#pragma once

// Call first thing at boot: the battery can only be measured ~200 ms later.
void battery_prepare();

// True when powered over USB; the battery can't be measured then.
bool on_usb();

// Charge of the LiPo battery in percent (0-100). Waits if called too soon
// after battery_prepare().
int battery_percent();
