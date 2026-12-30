# Limitations

The ESP Rowing Monitor has several limitations that users should be aware of.

## Supported chips

Only the ESP32 and the ESP32-S3 chips are supported. Other members of the ESP32 family (e.g. ESP32-C3 or ESP32-C6) cannot be used, please see [Supported chips](installation.md#supported-chips) for the details.

## CPU power and resource limitation of ESP32 chip

The ESP32 chip is available in a single core or dual core version with a clock speed of 240MHz. I recommend using the dual core (ESP32-S3 or wroom32) as the tests were done on dual core ESP32. Please note that the extended BLE metrics seem not to work on these chip version ESP32-D0WD-V3 (e.g. wemos d1 32, or dev kit v4).

Please note that the SD card write only works with the dual core version as the actual writing is offloaded to the second core.

The algorithm used for calculating the necessary data for stroke detection can become rather CPU hungry. In a nutshell, the issue is that the Theil-Sen Quadratic Regression is O(N&#178;), which means that as the size of the `IMPULSE_DATA_ARRAY_LENGTH` increases, the time required to complete the calculations increases exponentially (for more information, please see [this explanation](https://github.com/laberning/openrowingmonitor/blob/v1beta/docs/physics_openrowingmonitor.md#use-of-quadratic-theil-senn-regression-for-determining-%CE%B1-and-%CF%89-based-on-time-and-%CE%B8)).

I measured the execution time of one loop iteration (stroke calculation, metrics copy and filter) on every impulse with the CPU cycle counter on an ESP32-S3 (Lolin S3 Mini, 240MHz). The table below shows the mean and the worst case (the sum of the slowest case of each step, so a slight overestimate) for the current version. For the method and details see the [performance audit](./performance-audit.md).

| `IMPULSE_DATA_ARRAY_LENGTH` | Double precision, mean / worst (us) | Float precision, mean / worst (us) |
| :---: | :---: | :---: |
| 18 | 3201 / 4059 | 838 / 1412 |
| 15 | 2182 / 2830 | 628 / 1182 |
| 12 | 1493 / 2038 | 469 / 1028 |
| 9 | 911 / 1414 | 341 / 787 |
| 8 | 754 / 1260 | 304 / 773 |
| 7 | 620 / 1120 | 271 / 698 |
| 6 | 513 / 1027 | 240 / 667 |
| 5 | 420 / 907 | 215 / 647 |
| 3 | 265 / 765 | 167 / 641 |

The double precision column shows that with an `IMPULSE_DATA_ARRAY_LENGTH` size of 18, the total execution time of the calculations on every impulse is around 3.2ms on average and up to 4.1ms in the worst case if double precision is used. This could cause issues, for instance, when a new impulse comes in before the previous calculation is finished. Due to this, currently, the compiler does not allow an `IMPULSE_DATA_ARRAY_LENGTH` size higher than 16 (and double precision) and gives a warning at 15.

As an example, on my setup, I use 3 impulses per rotation. Based on my experience, the delta times cannot dip below 10ms. So with an `IMPULSE_DATA_ARRAY_LENGTH` size of 7 (execution time with double is approximately 0.6ms on average and 1.1ms at worst), this should be pretty much fine.

On other machine where 6 impulse per rotation happens, thanks to the more efficient algorithm, for an `IMPULSE_DATA_ARRAY_LENGTH` size of 12 with double precision can be used safely (1.5ms on average, 2.0ms at worst) as the delta times should not dip below 2.3ms, giving sufficient buffer time for BLE updates to run.
_Note: on a dual core MCU frequent BLE related tasks are offloaded to the second core, and the ISR and the algorithm - along with small one-off and less frequent tasks - run on the main core, so strictly speaking these functions should not interfere on a dual core ESP32._

If, for some reason, testing shows that a higher value for the `IMPULSE_DATA_ARRAY_LENGTH` size is necessary, the execution time can be reduced to some extent if float precision is used instead of double (see the last column above). This is due to the fact that on the 32bit ESP32 MCU doubles are emulated hence, performance suffers.

Using float precision instead of double precision, of course, reduces the precision but shaves off the execution times significantly (notice the 3.2ms compared to 0.8ms on average for 18 data points). I have not run extensive testing on this, but for the limited simulations I run, this did not make a significant difference.

The below picture shows that the blue chart cuts some corners but generally follows the same curve (which does not mean that in certain edge cases the reduced precision does not create errors).

![Float vs. Double](imgs/float-vs-double.jpg)

Generally the execution time under the new algorithm shows a second degree polynomial where time is dependent on the `IMPULSE_DATA_ARRAY_LENGTH` size:

![Float vs. Double Curves](imgs/float-vs-double-curves.jpg)

Another limitation related to CPU speed is the refresh rate of the BLE peripherals. The refresh rate is intentionally limited to conserve resources. For example, extended BLE metrics and related notifications are generally updated on a new stroke or after the configured minimum idle update interval when no new stroke is detected during that period.

In addition, based on testing the ESP32-S3 chip, for example on a Lolin S3 Mini board, is significantly more efficient than the older WROOM chips. Depending on the `IMPULSE_DATA_ARRAY_LENGTH` value the performance improvement is between 40-10%.

Based on this, this chip is now the clearly recommended chip for the purpose of this project.

## Runtime settings

ESP Rowing Monitor can be compiled with the `ENABLE_RUNTIME_SETTINGS` flag, please refer to [settings](./settings.md#enable_runtime_settings), which allows changing supported rower-specific settings without recompilation. This has a small performance cost because the compiler cannot inline these values as compile-time constants and instead needs to access them from shared state. In order to limit the performance hit as much as possible, the settings object is copied at startup and does not change fully without a device restart.

## Noise filtering

Unlike ORM, the ESP Rowing Monitor has limited noise filtering capabilities on the ISR level. ESP Rowing Monitor implements only one impulse noise filter based on the minimum required time between impulses. This means that the hardware used for sensing should produce clean impulses, and reed switches with bounce may not yield accurate results. However, if the impulses per revolution are low, for example 1, and the minimum time between impulses can be set to a sufficiently high value, it may still work.

Please see [Sensor signal filter settings](settings.md#sensor-signal-filter-settings) for more details.

## Impulse timing

Impulse timestamps are latched in hardware by the MCPWM capture peripheral, so they are largely unaffected by interrupt latency. The capture timestamps are aligned to the system clock at the first impulse, so the first few impulses of a session may still carry some interrupt latency error. The capture interrupt is held off while the flash is being written (e.g. saving settings). A single impulse in such a window keeps its correct timestamp, but if two or more impulses arrive in the same window only the last one is registered. The first impulse after more than 50 seconds of inactivity is timed by the system clock instead of the capture timer, as the capture counter wraps around every 53.69 seconds.

## BLE and connectivity

The ESP Rowing Monitor does not support heart rate monitors directly, but it is possible to add heart rate monitor capabilities through the WebGUI (with some limitations) using the browser BLE API.

The ESP Rowing Monitor is unlikely to support ANT+ protocol, as setting up the necessary hardware (ANT+ radio) has proven to be challenging and no success has been achieved in loading the ANT network processor firmware on tested chips.

The ESP Rowing Monitor exposes BLE Cycling Power Profile and Cycling Speed and Cadence Profile, which is a slight workaround. The wheel circumference should be set to 10mm in order for clients to show correct metrics (please see [this](settings.md) for more information). Note that in cases, such as with Garmin watches, the data from these profiles may only show up if the activity is set as cycling, and may not work with Garmin rowing activity profile. Manual activity type change may be needed for certain devices, such as Garmin FR255.
