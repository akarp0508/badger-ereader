#include "battery.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"

// Pin numbers come from the SDK's board file (pimoroni_badger2040.h).
//   BAT_SENSE   battery voltage through a divide-by-3 resistor divider
//   1V2_REF     a 1.24 V reference, switched on by VREF_POWER
//
// The ADC measures against the 3.3 V supply, but that supply sags as the
// battery runs down. So we also measure the known 1.24 V reference to find out
// what the supply really is, and correct the battery reading with it.
constexpr float REFERENCE_VOLTS = 1.24f;
constexpr float DIVIDER = 3.0f;
constexpr int ADC_MAX = 4095;  // 12-bit ADC

// LiPo resting voltage to charge. A LiPo's voltage stays flat over most of its
// charge and drops fast near empty, so a straight line from 3.2 to 4.2 V would
// read too high for long and then fall off a cliff.
struct CurvePoint {
    float volts;
    int percent;
};
constexpr CurvePoint LIPO_CURVE[] = {
    {3.30f, 0}, {3.60f, 5}, {3.70f, 10}, {3.75f, 25}, {3.80f, 40},
    {3.85f, 55}, {3.90f, 65}, {4.00f, 80}, {4.10f, 90}, {4.20f, 100},
};

// ADC inputs are numbered from GPIO 26: GPIO 28 is input 2, GPIO 29 is input 3.
static float average_reading(uint pin) {
    adc_select_input(pin - 26);
    adc_read();  // the first sample after switching inputs can be off: drop it
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) sum += adc_read();
    return sum / 16.0f;
}

// When the sense pin can be read: set by battery_prepare().
static absolute_time_t ready_time;

void battery_prepare() {
    // At power-on every pin has its pull-down on, which drains the capacitor
    // behind the battery divider. Switching the pin to analog removes it, but
    // the high-value divider then has to charge the capacitor back up.
    // Measured on the board: time constant ~50 ms; 200 ms still reads 0.09 V
    // low, 500 ms is within 0.002 V of the final value.
    adc_init();
    adc_gpio_init(BADGER2040_BAT_SENSE_PIN);
    adc_gpio_init(BADGER2040_1V2_REF_PIN);
    ready_time = make_timeout_time_ms(500);
}

static float battery_volts() {
    sleep_until(ready_time);

    gpio_init(BADGER2040_VREF_POWER_PIN);
    gpio_set_dir(BADGER2040_VREF_POWER_PIN, GPIO_OUT);
    gpio_put(BADGER2040_VREF_POWER_PIN, true);
    sleep_ms(1);  // let the reference settle

    float supply_volts = REFERENCE_VOLTS * ADC_MAX / average_reading(BADGER2040_1V2_REF_PIN);
    float battery = average_reading(BADGER2040_BAT_SENSE_PIN) / ADC_MAX * supply_volts * DIVIDER;

    gpio_put(BADGER2040_VREF_POWER_PIN, false);  // the reference costs power
    return battery;
}

bool on_usb() {
    gpio_init(BADGER2040_VBUS_DETECT_PIN);
    gpio_set_dir(BADGER2040_VBUS_DETECT_PIN, GPIO_IN);
    return gpio_get(BADGER2040_VBUS_DETECT_PIN);
}

int battery_percent() {
    float volts = battery_volts();

    // Find the two curve points around the voltage and interpolate between them.
    const int last = sizeof(LIPO_CURVE) / sizeof(LIPO_CURVE[0]) - 1;
    if (volts <= LIPO_CURVE[0].volts) return 0;
    if (volts >= LIPO_CURVE[last].volts) return 100;
    int i = 1;
    while (volts > LIPO_CURVE[i].volts) i++;
    const CurvePoint &low = LIPO_CURVE[i - 1], &high = LIPO_CURVE[i];
    float fraction = (volts - low.volts) / (high.volts - low.volts);
    return low.percent + fraction * (high.percent - low.percent);
}
