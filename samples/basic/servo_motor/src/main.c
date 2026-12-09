/*
 * Copyright (c) 2016 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file Sample app to demonstrate servomotor control
 */

#include <zephyr/device.h>
#include <zephyr/drivers/servo.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

#define SERVO_NODE DT_NODELABEL(servo)

static const struct device *const servo = DEVICE_DT_GET(SERVO_NODE);
static const int32_t min_position = DT_PROP(SERVO_NODE, min_position);
static const int32_t max_position = DT_PROP(SERVO_NODE, max_position);

#define STEP 10000

enum direction {
	DOWN,
	UP,
};

int main(void)
{
	int32_t position = min_position;
	enum direction dir = UP;
	int ret;

	printk("Servomotor control\n");

	if (!device_is_ready(servo)) {
		printk("Error: servo device %s is not ready\n", servo->name);
		return 0;
	}

	ret = servo_set_position(servo, position);
	if (ret < 0) {
		printk("Error %d: failed to set position\n", ret);
		return 0;
	}

	ret = servo_enable(servo);
	if (ret < 0) {
		printk("Error %d: failed to enable servo\n", ret);
		return 0;
	}

	while (1) {
		k_sleep(K_SECONDS(1));

		if (dir == DOWN) {
			position -= STEP;

			if (position <= min_position) {
				dir = UP;
				position = min_position;
			}
		} else {
			position += STEP;

			if (position >= max_position) {
				dir = DOWN;
				position = max_position;
			}
		}

		ret = servo_set_position(servo, position);
		if (ret < 0) {
			printk("Error %d: failed to set position\n", ret);
			return 0;
		}
	}
	return 0;
}
