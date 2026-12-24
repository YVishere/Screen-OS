# mcu_esp32_s3

TODO: add support for the second core (`appcpu`); for now everything runs on the first core (`procpu`), because Zephyr 4.4.2 cannot schedule threads across both ESP32-S3 cores and the second one needs its own separate image.

Zephyr support for running threads on both cores is in progress in [zephyrproject-rtos/zephyr#120082](https://github.com/zephyrproject-rtos/zephyr/pull/120082); once it is in a release, the Docker image has to be updated to that version.
